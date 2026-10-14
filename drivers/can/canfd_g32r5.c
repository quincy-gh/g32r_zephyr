/**
 * @file canfd_g32r5.c
 * @brief G32R502 CAN FD as a Zephyr CAN controller
 *
 * Bosch M_CAN. One dedicated TX buffer, 16 standard filters, 8 extended
 * filters and an 8-deep RX FIFO0 of 64-byte elements. G32R501 has no
 * CAN FD controller.
 *
 * Standard identifiers are stored left-aligned in the 29-bit message-RAM
 * ID field (ID << 18). Filter elements use the raw 11-bit or 29-bit value.
 * Transmitter delay compensation is off. clock-id 1 is APBCLK, the reset
 * source selected by CANFD_selectClockSource().
 */

#define DT_DRV_COMPAT geehy_g32r5_canfd

#include <errno.h>
#include <stdint.h>
#include <string.h>

#include <zephyr/drivers/can.h>
#include <zephyr/drivers/clock_control.h>
#include <zephyr/drivers/pinctrl.h>
#include <zephyr/irq.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/util.h>

LOG_MODULE_REGISTER(canfd_g32r5, CONFIG_CAN_LOG_LEVEL);

#include "canfd.h"
#include "inc/stw_types.h"
#include "sysctl.h"

#define G32R5_CANFD_STD_FILTERS 16U
#define G32R5_CANFD_EXT_FILTERS 8U
#define G32R5_CANFD_RX_FIFO     8U
#define G32R5_CANFD_TX_BUF      0U

struct g32r5_canfd_rx {
	can_rx_callback_t cb;
	void *user;
	bool used;
};

struct g32r5_canfd_config {
	struct can_driver_config common;
	uint32_t base;
	uint8_t clock_id;
	const struct pinctrl_dev_config *pinctrl;
	void (*irq_config)(void);
};

struct g32r5_canfd_data {
	struct can_driver_data common;
	struct k_mutex lock;
	uint32_t core_clock;
	bool ram_ready;
	struct can_timing nominal;
	struct can_timing data_phase;
	bool nominal_valid;
	bool data_valid;
	struct g32r5_canfd_rx std_rx[G32R5_CANFD_STD_FILTERS];
	struct g32r5_canfd_rx ext_rx[G32R5_CANFD_EXT_FILTERS];
	can_tx_callback_t tx_cb;
	void *tx_user;
	bool tx_busy;
	enum can_state last_state;
};

static const uint32_t g32r5_canfd_intr_mask =
	CANFD_INTR_SRC_RX_FIFO0_NEW_MSG | CANFD_INTR_SRC_RX_FIFO0_FULL |
	CANFD_INTR_SRC_RX_FIFO0_MSG_LOST | CANFD_INTR_SRC_TRANS_COMPLETE |
	CANFD_INTR_SRC_ERR_PASSIVE | CANFD_INTR_SRC_WARNING_STATUS |
	CANFD_INTR_SRC_BUS_OFF_STATUS;

static int g32r5_canfd_check_timing(const struct can_timing *timing, bool data_phase)
{
	uint32_t seg1 = timing->prop_seg + timing->phase_seg1;
	uint32_t seg1_max = data_phase ? 32U : 256U;
	uint32_t seg2_max = data_phase ? 16U : 128U;
	uint32_t sjw_max = data_phase ? 16U : 128U;
	uint32_t psc_max = data_phase ? 32U : 512U;

	if ((timing->prescaler < 1U) || (timing->prescaler > psc_max) || (seg1 < 1U) ||
	    (seg1 > seg1_max) || (timing->phase_seg2 < 1U) || (timing->phase_seg2 > seg2_max) ||
	    (timing->sjw < 1U) || (timing->sjw > sjw_max) || (timing->sjw > timing->phase_seg2)) {
		return -EINVAL;
	}
	return 0;
}

static void g32r5_canfd_pack_timing(CANFD_BitTimingParams *out, const struct can_timing *nom,
				    const struct can_timing *data)
{
	memset(out, 0, sizeof(*out));
	out->nomRatePrescalar = nom->prescaler - 1U;
	out->nomTimeSeg1 = nom->prop_seg + nom->phase_seg1 - 1U;
	out->nomTimeSeg2 = nom->phase_seg2 - 1U;
	out->nomSynchJumpWidth = nom->sjw - 1U;
	out->dataRatePrescalar = data->prescaler - 1U;
	out->dataTimeSeg1 = data->prop_seg + data->phase_seg1 - 1U;
	out->dataTimeSeg2 = data->phase_seg2 - 1U;
	out->dataSynchJumpWidth = data->sjw - 1U;
}

static int g32r5_canfd_program_timing(const struct g32r5_canfd_data *data, uint32_t base)
{
	CANFD_BitTimingParams params;

	if (!data->nominal_valid || !data->data_valid) {
		return -EINVAL;
	}
	g32r5_canfd_pack_timing(&params, &data->nominal, &data->data_phase);
	if (CANFD_setBitTime(base, &params) != STW_SOK) {
		return -EINVAL;
	}
	return 0;
}

static int g32r5_canfd_program_mode(const struct device *dev)
{
	const struct g32r5_canfd_config *cfg = dev->config;
	struct g32r5_canfd_data *data = dev->data;
	CANFD_InitParams init;
	CANFD_ConfigParams config;
	bool fd = (data->common.mode & CAN_MODE_FD) != 0;

	memset(&init, 0, sizeof(init));
	init.fdMode = fd ? 1U : 0U;
	init.brsEnable = fd ? 1U : 0U;
	init.darEnable = ((data->common.mode & CAN_MODE_ONE_SHOT) != 0) ? 1U : 0U;
	if (CANFD_init(cfg->base, &init) != STW_SOK) {
		return -EIO;
	}

	memset(&config, 0, sizeof(config));
	config.monEnable = ((data->common.mode & CAN_MODE_LISTENONLY) != 0) ? 1U : 0U;
	config.filterConfig.anfs = 2U;
	config.filterConfig.anfe = 2U;
	if (CANFD_config(cfg->base, &config) != STW_SOK) {
		return -EIO;
	}

	CANFD_lpbkModeEnable(cfg->base, CANFD_LPBK_MODE_INTERNAL,
			     ((data->common.mode & CAN_MODE_LOOPBACK) != 0) ? 1U : 0U);
	return g32r5_canfd_program_timing(data, cfg->base);
}

static int g32r5_canfd_setup_ram(uint32_t base)
{
	CANFD_MsgRAMConfigParams ram;
	uint32_t elem_bytes = CANFD_getMsgObjSize(CANFD_ELEM_SIZE_64BYTES) * 4U;
	uint32_t cursor = 0U;

	memset(&ram, 0, sizeof(ram));
	ram.flssa = cursor;
	ram.lss = G32R5_CANFD_STD_FILTERS;
	cursor += G32R5_CANFD_STD_FILTERS * CANFD_MSGRAM_STD_ID_FILTER_SIZE_WORDS * 4U;
	ram.flesa = cursor;
	ram.lse = G32R5_CANFD_EXT_FILTERS;
	cursor += G32R5_CANFD_EXT_FILTERS * CANFD_MSGRAM_EXT_ID_FILTER_SIZE_WORDS * 4U;
	ram.txStartAddr = cursor;
	ram.txBufNum = 1U;
	ram.txBufElemSize = CANFD_ELEM_SIZE_64BYTES;
	cursor += elem_bytes;
	ram.rxFIFO0startAddr = cursor;
	ram.rxFIFO0size = G32R5_CANFD_RX_FIFO;
	ram.rxFIFO0ElemSize = CANFD_ELEM_SIZE_64BYTES;
	ram.rxFIFO1ElemSize = CANFD_ELEM_SIZE_64BYTES;
	ram.rxBufElemSize = CANFD_ELEM_SIZE_64BYTES;
	return (CANFD_msgRAMConfig(base, &ram) == STW_SOK) ? 0 : -EIO;
}

static void g32r5_canfd_frame_from_elem(struct can_frame *frame, const CANFD_RxBufElement *elem)
{
	uint8_t nbytes;
	uint8_t i;

	memset(frame, 0, sizeof(*frame));
	frame->dlc = (uint8_t)elem->dlc;
	if (elem->xtd != 0U) {
		frame->id = elem->id & CAN_EXT_ID_MASK;
		frame->flags |= CAN_FRAME_IDE;
	} else {
		frame->id = (elem->id >> 18) & CAN_STD_ID_MASK;
	}
	if (elem->rtr != 0U) {
		frame->flags |= CAN_FRAME_RTR;
	}
	if (elem->fdf != 0U) {
		frame->flags |= CAN_FRAME_FDF;
	}
	if (elem->brs != 0U) {
		frame->flags |= CAN_FRAME_BRS;
	}
	if (elem->esi != 0U) {
		frame->flags |= CAN_FRAME_ESI;
	}
	nbytes = can_dlc_to_bytes(frame->dlc);
	for (i = 0; i < nbytes; i++) {
		frame->data[i] = (uint8_t)elem->data[i];
	}
}

static enum can_state g32r5_canfd_read_state(uint32_t base, struct can_bus_err_cnt *err)
{
	CANFD_ProtocolStatus prot;
	CANFD_ErrCntStatus cnt;
	enum can_state state;

	memset(&prot, 0, sizeof(prot));
	memset(&cnt, 0, sizeof(cnt));
	CANFD_getProtocolStatus(base, &prot);
	CANFD_getErrCounters(base, &cnt);
	if (prot.busOffStatus != 0U) {
		state = CAN_STATE_BUS_OFF;
	} else if (prot.errPassive != 0U) {
		state = CAN_STATE_ERROR_PASSIVE;
	} else if (prot.warningStatus != 0U) {
		state = CAN_STATE_ERROR_WARNING;
	} else {
		state = CAN_STATE_ERROR_ACTIVE;
	}
	if (err != NULL) {
		err->tx_err_cnt = (uint8_t)MIN(cnt.transErrLogCnt, 255U);
		err->rx_err_cnt = (uint8_t)MIN(cnt.recErrCnt, 255U);
	}
	return state;
}

static void g32r5_canfd_report_state(const struct device *dev, enum can_state state,
				     struct can_bus_err_cnt err)
{
	struct g32r5_canfd_data *data = dev->data;

	if (state == data->last_state) {
		return;
	}
	data->last_state = state;
	can_fire_state_change_callbacks(dev, state, err);
}

static void g32r5_canfd_dispatch_rx(const struct device *dev, const CANFD_RxBufElement *elem)
{
	struct g32r5_canfd_data *data = dev->data;
	struct g32r5_canfd_rx *slot = NULL;
	struct can_frame frame;

	if (elem->anmf != 0U) {
		return;
	}
	if (elem->xtd != 0U) {
		if (elem->fidx < G32R5_CANFD_EXT_FILTERS) {
			slot = &data->ext_rx[elem->fidx];
		}
	} else if (elem->fidx < G32R5_CANFD_STD_FILTERS) {
		slot = &data->std_rx[elem->fidx];
	}
	if ((slot == NULL) || !slot->used || (slot->cb == NULL)) {
		return;
	}
	g32r5_canfd_frame_from_elem(&frame, elem);
	slot->cb(dev, &frame, slot->user);
}

static void g32r5_canfd_drain_rx(const struct device *dev)
{
	const struct g32r5_canfd_config *cfg = dev->config;
	CANFD_RxFIFOStatus fifo;
	int guard = (int)G32R5_CANFD_RX_FIFO + 1;

	while (guard-- > 0) {
		CANFD_RxBufElement elem;

		memset(&fifo, 0, sizeof(fifo));
		fifo.num = CANFD_RX_FIFO_NUM_0;
		CANFD_getRxFIFOStatus(cfg->base, &fifo);
		if (fifo.fillLvl == 0U) {
			break;
		}
		memset(&elem, 0, sizeof(elem));
		CANFD_readMsgRam(cfg->base, CANFD_MEM_TYPE_FIFO, 0U, CANFD_RX_FIFO_NUM_0, &elem);
		CANFD_writeRxFIFOAck(cfg->base, CANFD_RX_FIFO_NUM_0, fifo.getIdx);
		g32r5_canfd_dispatch_rx(dev, &elem);
	}
}

static void g32r5_canfd_isr(const struct device *dev)
{
	const struct g32r5_canfd_config *cfg = dev->config;
	struct g32r5_canfd_data *data = dev->data;
	uint32_t pending = CANFD_getIntrStatus(cfg->base);
	can_tx_callback_t tx_cb = NULL;
	void *tx_user = NULL;

	if (pending == 0U) {
		return;
	}
	CANFD_clearIntrStatus(cfg->base, pending);

	if ((pending & (CANFD_INTR_SRC_RX_FIFO0_NEW_MSG | CANFD_INTR_SRC_RX_FIFO0_FULL)) != 0U) {
		g32r5_canfd_drain_rx(dev);
	}
	if ((pending & CANFD_INTR_SRC_RX_FIFO0_MSG_LOST) != 0U) {
		CAN_STATS_RX_OVERRUN_INC(dev);
	}
	if ((pending & CANFD_INTR_SRC_TRANS_COMPLETE) != 0U) {
		unsigned int key = irq_lock();

		if (data->tx_busy) {
			tx_cb = data->tx_cb;
			tx_user = data->tx_user;
			data->tx_cb = NULL;
			data->tx_user = NULL;
			data->tx_busy = false;
		}
		irq_unlock(key);
	}
	if ((pending & (CANFD_INTR_SRC_BUS_OFF_STATUS | CANFD_INTR_SRC_ERR_PASSIVE |
			CANFD_INTR_SRC_WARNING_STATUS)) != 0U) {
		struct can_bus_err_cnt err = {0};
		enum can_state state = g32r5_canfd_read_state(cfg->base, &err);

		if (data->common.started) {
			g32r5_canfd_report_state(dev, state, err);
		}
	}
	if (tx_cb != NULL) {
		tx_cb(dev, 0, tx_user);
	}
}

static int g32r5_canfd_get_capabilities(const struct device *dev, can_mode_t *cap)
{
	ARG_UNUSED(dev);
	*cap = CAN_MODE_NORMAL | CAN_MODE_LOOPBACK | CAN_MODE_LISTENONLY | CAN_MODE_ONE_SHOT |
	       CAN_MODE_FD;
	return 0;
}

static int g32r5_canfd_wait_mode(uint32_t base, uint32_t mode)
{
	int spins;

	for (spins = 0; spins < 100000; spins++) {
		if (CANFD_getOpMode(base) == mode) {
			return 0;
		}
	}
	return -EIO;
}

static int g32r5_canfd_start(const struct device *dev)
{
	const struct g32r5_canfd_config *cfg = dev->config;
	struct g32r5_canfd_data *data = dev->data;
	struct can_bus_err_cnt err = {0};
	int ret;

	k_mutex_lock(&data->lock, K_FOREVER);
	if (data->common.started) {
		k_mutex_unlock(&data->lock);
		return -EALREADY;
	}

	CANFD_setOpMode(cfg->base, CANFD_OPERATION_MODE_SW_INIT);
	ret = g32r5_canfd_wait_mode(cfg->base, CANFD_OPERATION_MODE_SW_INIT);
	if (ret == 0) {
		ret = g32r5_canfd_program_mode(dev);
	}
	if (ret == 0) {
		CANFD_enableIntr(cfg->base, g32r5_canfd_intr_mask, 1U);
		CANFD_selectIntrLine(cfg->base, g32r5_canfd_intr_mask, CANFD_INTR_LINE_NUM_0);
		CANFD_enableIntrLine(cfg->base, CANFD_INTR_LINE_NUM_0, 1U);
		CANFD_setOpMode(cfg->base, CANFD_OPERATION_MODE_NORMAL);
		ret = g32r5_canfd_wait_mode(cfg->base, CANFD_OPERATION_MODE_NORMAL);
	}
	if (ret == 0) {
		data->common.started = true;
		data->last_state = CAN_STATE_STOPPED;
	}
	k_mutex_unlock(&data->lock);
	if (ret == 0) {
		g32r5_canfd_report_state(dev, CAN_STATE_ERROR_ACTIVE, err);
	}
	return ret;
}

static int g32r5_canfd_stop(const struct device *dev)
{
	const struct g32r5_canfd_config *cfg = dev->config;
	struct g32r5_canfd_data *data = dev->data;
	can_tx_callback_t tx_cb;
	void *tx_user;
	unsigned int key;
	struct can_bus_err_cnt err = {0};
	int ret;

	k_mutex_lock(&data->lock, K_FOREVER);
	if (!data->common.started) {
		k_mutex_unlock(&data->lock);
		return -EALREADY;
	}

	CANFD_enableIntr(cfg->base, g32r5_canfd_intr_mask, 0U);
	CANFD_setOpMode(cfg->base, CANFD_OPERATION_MODE_SW_INIT);
	ret = g32r5_canfd_wait_mode(cfg->base, CANFD_OPERATION_MODE_SW_INIT);
	key = irq_lock();
	tx_cb = data->tx_cb;
	tx_user = data->tx_user;
	data->tx_cb = NULL;
	data->tx_user = NULL;
	data->tx_busy = false;
	data->common.started = false;
	data->last_state = CAN_STATE_ERROR_ACTIVE;
	irq_unlock(key);
	k_mutex_unlock(&data->lock);

	if (tx_cb != NULL) {
		tx_cb(dev, -ENETDOWN, tx_user);
	}
	g32r5_canfd_report_state(dev, CAN_STATE_STOPPED, err);
	return ret;
}

static int g32r5_canfd_set_mode(const struct device *dev, can_mode_t mode)
{
	struct g32r5_canfd_data *data = dev->data;
	can_mode_t allowed = CAN_MODE_LOOPBACK | CAN_MODE_LISTENONLY | CAN_MODE_ONE_SHOT |
			     CAN_MODE_FD;

	if ((mode & ~allowed) != 0) {
		return -ENOTSUP;
	}

	k_mutex_lock(&data->lock, K_FOREVER);
	if (data->common.started) {
		k_mutex_unlock(&data->lock);
		return -EBUSY;
	}
	data->common.mode = mode;
	k_mutex_unlock(&data->lock);
	return 0;
}

static int g32r5_canfd_set_timing(const struct device *dev, const struct can_timing *timing)
{
	const struct g32r5_canfd_config *cfg = dev->config;
	struct g32r5_canfd_data *data = dev->data;
	int ret;

	ret = g32r5_canfd_check_timing(timing, false);
	if (ret < 0) {
		return ret;
	}

	k_mutex_lock(&data->lock, K_FOREVER);
	if (data->common.started) {
		k_mutex_unlock(&data->lock);
		return -EBUSY;
	}
	data->nominal = *timing;
	data->nominal_valid = true;
	ret = data->ram_ready ? g32r5_canfd_program_timing(data, cfg->base) : 0;
	k_mutex_unlock(&data->lock);
	return ret;
}

static int g32r5_canfd_set_timing_data(const struct device *dev, const struct can_timing *timing)
{
	const struct g32r5_canfd_config *cfg = dev->config;
	struct g32r5_canfd_data *data = dev->data;
	int ret;

	ret = g32r5_canfd_check_timing(timing, true);
	if (ret < 0) {
		return ret;
	}

	k_mutex_lock(&data->lock, K_FOREVER);
	if (data->common.started) {
		k_mutex_unlock(&data->lock);
		return -EBUSY;
	}
	data->data_phase = *timing;
	data->data_valid = true;
	ret = data->ram_ready ? g32r5_canfd_program_timing(data, cfg->base) : 0;
	k_mutex_unlock(&data->lock);
	return ret;
}

static int g32r5_canfd_send(const struct device *dev, const struct can_frame *frame,
			    k_timeout_t timeout, can_tx_callback_t callback, void *user_data)
{
	const struct g32r5_canfd_config *cfg = dev->config;
	struct g32r5_canfd_data *data = dev->data;
	CANFD_TxBufElement elem;
	uint8_t nbytes;
	uint8_t i;
	unsigned int key;
	int ret;

	ARG_UNUSED(timeout);

	if (frame == NULL) {
		return -EINVAL;
	}
	if (frame->dlc > CANFD_MAX_DLC) {
		return -EINVAL;
	}
	if (((frame->flags & CAN_FRAME_FDF) == 0) && (frame->dlc > CAN_MAX_DLC)) {
		return -EINVAL;
	}
	if (((frame->flags & CAN_FRAME_FDF) != 0) && ((data->common.mode & CAN_MODE_FD) == 0)) {
		return -ENOTSUP;
	}

	memset(&elem, 0, sizeof(elem));
	elem.rtr = ((frame->flags & CAN_FRAME_RTR) != 0) ? 1U : 0U;
	elem.xtd = ((frame->flags & CAN_FRAME_IDE) != 0) ? 1U : 0U;
	elem.esi = ((frame->flags & CAN_FRAME_ESI) != 0) ? 1U : 0U;
	elem.dlc = frame->dlc;
	elem.brs = ((frame->flags & CAN_FRAME_BRS) != 0) ? 1U : 0U;
	elem.fdf = ((frame->flags & CAN_FRAME_FDF) != 0) ? 1U : 0U;
	if (elem.xtd != 0U) {
		elem.id = frame->id & CAN_EXT_ID_MASK;
	} else {
		elem.id = (frame->id & CAN_STD_ID_MASK) << 18;
	}
	nbytes = can_dlc_to_bytes(frame->dlc);
	for (i = 0; i < nbytes; i++) {
		elem.data[i] = frame->data[i];
	}

	k_mutex_lock(&data->lock, K_FOREVER);
	if (!data->common.started) {
		k_mutex_unlock(&data->lock);
		return -ENETDOWN;
	}

	key = irq_lock();
	if (data->tx_busy) {
		irq_unlock(key);
		k_mutex_unlock(&data->lock);
		return -EBUSY;
	}
	data->tx_busy = true;
	data->tx_cb = callback;
	data->tx_user = user_data;
	CANFD_writeMsgRam(cfg->base, CANFD_MEM_TYPE_BUF, G32R5_CANFD_TX_BUF, &elem);
	ret = CANFD_txBufAddReq(cfg->base, G32R5_CANFD_TX_BUF);
	if (ret != STW_SOK) {
		data->tx_busy = false;
		data->tx_cb = NULL;
		data->tx_user = NULL;
		ret = -EIO;
	} else {
		ret = 0;
	}
	irq_unlock(key);
	k_mutex_unlock(&data->lock);
	return ret;
}

static int g32r5_canfd_add_rx_filter(const struct device *dev, can_rx_callback_t callback,
				     void *user_data, const struct can_filter *filter)
{
	const struct g32r5_canfd_config *cfg = dev->config;
	struct g32r5_canfd_data *data = dev->data;
	int slot = -ENOSPC;
	int i;
	bool ext;

	if ((callback == NULL) || (filter == NULL)) {
		return -EINVAL;
	}

	ext = (filter->flags & CAN_FILTER_IDE) != 0;
	k_mutex_lock(&data->lock, K_FOREVER);
	if (ext) {
		for (i = 0; i < (int)G32R5_CANFD_EXT_FILTERS; i++) {
			if (!data->ext_rx[i].used) {
				slot = i;
				break;
			}
		}
	} else {
		for (i = 0; i < (int)G32R5_CANFD_STD_FILTERS; i++) {
			if (!data->std_rx[i].used) {
				slot = i;
				break;
			}
		}
	}
	if (slot < 0) {
		k_mutex_unlock(&data->lock);
		return -ENOSPC;
	}

	if (ext) {
		CANFD_ExtMsgIDFilterElement elem = {
			.efid1 = filter->id & CAN_EXT_ID_MASK,
			.efid2 = filter->mask & CAN_EXT_ID_MASK,
			.efec = CANFD_STDFILTEC_FIFO0,
			.eft = CANFD_STDFILT_CLASSIC,
		};

		CANFD_addExtMsgIDFilter(cfg->base, (uint32_t)slot, &elem);
		data->ext_rx[slot].cb = callback;
		data->ext_rx[slot].user = user_data;
		data->ext_rx[slot].used = true;
		slot += (int)G32R5_CANFD_STD_FILTERS;
	} else {
		CANFD_StdMsgIDFilterElement elem = {
			.sfid1 = filter->id & CAN_STD_ID_MASK,
			.sfid2 = filter->mask & CAN_STD_ID_MASK,
			.sfec = CANFD_STDFILTEC_FIFO0,
			.sft = CANFD_STDFILT_CLASSIC,
		};

		CANFD_addStdMsgIDFilter(cfg->base, (uint32_t)slot, &elem);
		data->std_rx[slot].cb = callback;
		data->std_rx[slot].user = user_data;
		data->std_rx[slot].used = true;
	}
	k_mutex_unlock(&data->lock);
	return slot;
}

static void g32r5_canfd_remove_rx_filter(const struct device *dev, int filter_id)
{
	const struct g32r5_canfd_config *cfg = dev->config;
	struct g32r5_canfd_data *data = dev->data;

	if ((filter_id < 0) ||
	    (filter_id >= (int)(G32R5_CANFD_STD_FILTERS + G32R5_CANFD_EXT_FILTERS))) {
		return;
	}

	k_mutex_lock(&data->lock, K_FOREVER);
	if (filter_id < (int)G32R5_CANFD_STD_FILTERS) {
		CANFD_StdMsgIDFilterElement elem = {
			.sfec = CANFD_STDFILTEC_DISABLE,
			.sft = CANFD_STDFILT_DISABLED,
		};

		if (data->std_rx[filter_id].used) {
			CANFD_addStdMsgIDFilter(cfg->base, (uint32_t)filter_id, &elem);
			data->std_rx[filter_id].used = false;
			data->std_rx[filter_id].cb = NULL;
		}
	} else {
		int ext_id = filter_id - (int)G32R5_CANFD_STD_FILTERS;
		CANFD_ExtMsgIDFilterElement elem = {
			.efec = CANFD_STDFILTEC_DISABLE,
			.eft = CANFD_STDFILT_RANGE,
		};

		if (data->ext_rx[ext_id].used) {
			CANFD_addExtMsgIDFilter(cfg->base, (uint32_t)ext_id, &elem);
			data->ext_rx[ext_id].used = false;
			data->ext_rx[ext_id].cb = NULL;
		}
	}
	k_mutex_unlock(&data->lock);
}

static int g32r5_canfd_get_state(const struct device *dev, enum can_state *state,
				 struct can_bus_err_cnt *err_cnt)
{
	const struct g32r5_canfd_config *cfg = dev->config;
	struct g32r5_canfd_data *data = dev->data;
	struct can_bus_err_cnt err = {0};
	enum can_state hw_state;

	if (!data->common.started) {
		if (state != NULL) {
			*state = CAN_STATE_STOPPED;
		}
		if (err_cnt != NULL) {
			*err_cnt = err;
		}
		return 0;
	}

	hw_state = g32r5_canfd_read_state(cfg->base, &err);
	if (state != NULL) {
		*state = hw_state;
	}
	if (err_cnt != NULL) {
		*err_cnt = err;
	}
	return 0;
}

static int g32r5_canfd_get_core_clock(const struct device *dev, uint32_t *rate)
{
	*rate = ((struct g32r5_canfd_data *)dev->data)->core_clock;
	return 0;
}

static int g32r5_canfd_get_max_filters(const struct device *dev, bool ide)
{
	ARG_UNUSED(dev);
	return ide ? (int)G32R5_CANFD_EXT_FILTERS : (int)G32R5_CANFD_STD_FILTERS;
}

static DEVICE_API(can, g32r5_canfd_api) = {
	.get_capabilities = g32r5_canfd_get_capabilities,
	.start = g32r5_canfd_start,
	.stop = g32r5_canfd_stop,
	.set_mode = g32r5_canfd_set_mode,
	.set_timing = g32r5_canfd_set_timing,
	.send = g32r5_canfd_send,
	.add_rx_filter = g32r5_canfd_add_rx_filter,
	.remove_rx_filter = g32r5_canfd_remove_rx_filter,
	.get_state = g32r5_canfd_get_state,
	.get_core_clock = g32r5_canfd_get_core_clock,
	.get_max_filters = g32r5_canfd_get_max_filters,
	.timing_min = {
		.sjw = 1,
		.prop_seg = 0,
		.phase_seg1 = 1,
		.phase_seg2 = 1,
		.prescaler = 1,
	},
	.timing_max = {
		.sjw = 128,
		.prop_seg = 128,
		.phase_seg1 = 128,
		.phase_seg2 = 128,
		.prescaler = 512,
	},
	.set_timing_data = g32r5_canfd_set_timing_data,
	.timing_data_min = {
		.sjw = 1,
		.prop_seg = 0,
		.phase_seg1 = 1,
		.phase_seg2 = 1,
		.prescaler = 1,
	},
	.timing_data_max = {
		.sjw = 16,
		.prop_seg = 16,
		.phase_seg1 = 16,
		.phase_seg2 = 16,
		.prescaler = 32,
	},
};

static int g32r5_canfd_init(const struct device *dev)
{
	const struct g32r5_canfd_config *cfg = dev->config;
	struct g32r5_canfd_data *data = dev->data;
	const struct device *clk = DEVICE_DT_GET(DT_NODELABEL(sysclk));
	int ret;

	if (!device_is_ready(clk)) {
		return -ENODEV;
	}

	k_mutex_init(&data->lock);
	sys_slist_init(&data->common.state_change_callbacks);
	data->common.started = false;
	data->common.mode = CAN_MODE_FD;
	data->last_state = CAN_STATE_STOPPED;

	ret = clock_control_get_rate(clk, (clock_control_subsys_t)(int)cfg->clock_id,
				     &data->core_clock);
	if ((ret < 0) || (data->core_clock == 0U)) {
		return -EIO;
	}

	ret = pinctrl_apply_state(cfg->pinctrl, PINCTRL_STATE_DEFAULT);
	if ((ret < 0) && (ret != -ENOENT)) {
		return ret;
	}

	SysCtl_enablePeripheral(SYSCTL_PERIPH_CLK_CANFD);
	k_busy_wait(1);
	CANFD_selectClockSource(cfg->base, CANFD_CLOCK_SOURCE_APB);
	if (CANFD_requestAndWaitMemInit(cfg->base, 100000U) != STW_SOK) {
		return -EIO;
	}

	CANFD_setOpMode(cfg->base, CANFD_OPERATION_MODE_SW_INIT);
	ret = g32r5_canfd_wait_mode(cfg->base, CANFD_OPERATION_MODE_SW_INIT);
	if (ret < 0) {
		return ret;
	}

	ret = can_calc_timing(dev, &data->nominal, cfg->common.bitrate, cfg->common.sample_point);
	if (ret < 0) {
		return ret;
	}
	data->nominal_valid = true;
	ret = can_calc_timing_data(dev, &data->data_phase, cfg->common.bitrate_data,
				   cfg->common.sample_point_data);
	if (ret < 0) {
		return ret;
	}
	data->data_valid = true;

	ret = g32r5_canfd_setup_ram(cfg->base);
	if (ret < 0) {
		return ret;
	}
	data->ram_ready = true;
	ret = g32r5_canfd_program_mode(dev);
	if (ret < 0) {
		return ret;
	}

	cfg->irq_config();
	return 0;
}

#define G32R5_CANFD_INIT(inst)                                                                     \
	PINCTRL_DT_INST_DEFINE(inst);                                                              \
	static void g32r5_canfd_irq_##inst(void)                                                   \
	{                                                                                          \
		IRQ_CONNECT(DT_INST_IRQN(inst), DT_INST_IRQ(inst, priority), g32r5_canfd_isr,      \
			    DEVICE_DT_INST_GET(inst), 0);                                          \
		irq_enable(DT_INST_IRQN(inst));                                                    \
	}                                                                                          \
	static const struct g32r5_canfd_config g32r5_canfd_cfg_##inst = {                          \
		.common = CAN_DT_DRIVER_CONFIG_INST_GET(inst, 10000, 8000000),                     \
		.base = DT_INST_REG_ADDR(inst),                                                    \
		.clock_id = DT_INST_PROP(inst, clock_id),                                          \
		.pinctrl = PINCTRL_DT_INST_DEV_CONFIG_GET(inst),                                   \
		.irq_config = g32r5_canfd_irq_##inst,                                              \
	};                                                                                         \
	static struct g32r5_canfd_data g32r5_canfd_data_##inst;                                    \
	CAN_DEVICE_DT_INST_DEFINE(inst, g32r5_canfd_init, NULL, &g32r5_canfd_data_##inst,          \
				  &g32r5_canfd_cfg_##inst, POST_KERNEL, CONFIG_CAN_INIT_PRIORITY,  \
				  &g32r5_canfd_api);

DT_INST_FOREACH_STATUS_OKAY(G32R5_CANFD_INIT)
