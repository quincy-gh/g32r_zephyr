/**
 * @file can_g32r5.c
 * @brief G32R5 classic CAN as a Zephyr CAN controller
 *
 * DCAN with 32 message objects. Objects 1..16 are RX filters. Object 32
 * is the single TX mailbox, so a second send returns -EBUSY until the
 * TX interrupt runs. Payload is 8 bytes. G32R501 has CANA and CANB.
 * G32R502 has CANA only.
 *
 * The bit clock is the clock_control rate selected by clock-id. Internal
 * loopback does not depend on that rate matching an external bus.
 */

#define DT_DRV_COMPAT geehy_g32r5_can

#include <errno.h>
#include <stdint.h>
#include <string.h>

#include <zephyr/drivers/can.h>
#include <zephyr/drivers/clock_control.h>
#include <zephyr/drivers/pinctrl.h>
#include <zephyr/irq.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/barrier.h>
#include <zephyr/sys/util.h>

LOG_MODULE_REGISTER(can_g32r5, CONFIG_CAN_LOG_LEVEL);

#include "can.h"
#include "sysctl.h"

#define G32R5_CAN_RX_SLOTS 16U
#define G32R5_CAN_TX_OBJ   32U

struct g32r5_can_rx {
	can_rx_callback_t cb;
	void *user;
	bool used;
};

struct g32r5_can_config {
	struct can_driver_config common;
	uint32_t base;
	uint8_t clock_id;
	const struct pinctrl_dev_config *pinctrl;
	void (*irq_config)(void);
};

struct g32r5_can_data {
	struct can_driver_data common;
	struct k_mutex lock;
	uint32_t core_clock;
	struct g32r5_can_rx rx[G32R5_CAN_RX_SLOTS];
	can_tx_callback_t tx_cb;
	void *tx_user;
	bool tx_busy;
	enum can_state last_state;
};

/*
 * setupMessageObject() posts the IF1 command and returns. Drain the write
 * buffer before polling BUSY, otherwise the poll samples the flag before
 * the command reaches the peripheral and the next IF1 write aborts it.
 */
static void g32r5_can_if1_wait(uint32_t base)
{
	int spins = 0;

	barrier_dsync_fence_full();
	while (((HWREGH(base + CAN_O_IF1COM) & CAN_IF1COM_BUSYFLG) != 0U) && (spins < 10000)) {
		spins++;
	}
}

/*
 * Clear mailbox INTPND through IF2. The thread owns IF1 while it programs a
 * mailbox, so the ISR has to use the other interface.
 */
static void g32r5_can_clear_mbox_int(uint32_t base, uint32_t obj)
{
	int spins = 0;

	while (((HWREGH(base + CAN_O_IF2COM) & CAN_IF2COM_BUSYFLG) != 0U) && (spins < 10000)) {
		spins++;
	}
	HWREG_BP(base + CAN_O_IF2COM) = CAN_IF2COM_IPENDCLR | (obj & CAN_IF2COM_VALMNUM_M);
	spins = 0;
	barrier_dsync_fence_full();
	while (((HWREGH(base + CAN_O_IF2COM) & CAN_IF2COM_BUSYFLG) != 0U) && (spins < 10000)) {
		spins++;
	}
}

/*
 * Write payload and TxRqst in the same IF1 transfer. setupMessageObject()
 * returns while its transfer may still be running, and a later control-only
 * command can abort it.
 */
static void g32r5_can_commit_tx(uint32_t base, uint32_t obj, const uint8_t *data, uint16_t len)
{
	uint32_t word0 = 0U;
	uint32_t word1 = 0U;
	uint32_t i;

	for (i = 0U; (i < len) && (i < 4U); i++) {
		word0 |= (uint32_t)data[i] << (8U * i);
	}
	for (; (i < len) && (i < 8U); i++) {
		word1 |= (uint32_t)data[i] << (8U * (i - 4U));
	}

	HWREG_BP(base + CAN_O_IF1DATAA) = word0;
	HWREG_BP(base + CAN_O_IF1DATAB) = word1;
	HWREG_BP(base + CAN_O_IF1MCTRL) |= CAN_IF1MCTRL_TXREQEN | CAN_IF1MCTRL_NDATA;
	HWREG_BP(base + CAN_O_IF1COM) = CAN_IF1COM_ACCARB | CAN_IF1COM_ACCCTRL | CAN_IF1COM_ACCMASK |
					CAN_IF1COM_DATABYTEA | CAN_IF1COM_DATABYTEB |
					CAN_IF1COM_TXREQCFG | CAN_IF1COM_RWCFG |
					(obj & CAN_IF1COM_VALMNUM_M);
}

static int g32r5_can_clock_on(uint32_t base)
{
	switch (base) {
	case CANA_BASE:
		SysCtl_enablePeripheral(SYSCTL_PERIPH_CLK_CANA);
		return 0;
#if defined(CANB_BASE)
	case CANB_BASE:
		SysCtl_enablePeripheral(SYSCTL_PERIPH_CLK_CANB);
		return 0;
#endif
	default:
		return -ENODEV;
	}
}

static int g32r5_can_apply_timing(uint32_t base, const struct can_timing *timing)
{
	uint32_t seg1 = timing->prop_seg + timing->phase_seg1;
	uint16_t prescaler;
	uint16_t extension;
	uint16_t tseg1;
	uint16_t tseg2;
	uint16_t sjw;

	if ((timing->prescaler < 1U) || (timing->prescaler > 1024U) || (seg1 < 2U) ||
	    (seg1 > 16U) || (timing->phase_seg2 < 1U) || (timing->phase_seg2 > 8U) ||
	    (timing->sjw < 1U) || (timing->sjw > 4U) || (timing->sjw > timing->phase_seg2)) {
		return -EINVAL;
	}

	/* BTR stores the quanta counts minus one. BRP is 10 bits, split 6+4. */
	prescaler = (uint16_t)((timing->prescaler - 1U) % 64U);
	extension = (uint16_t)((timing->prescaler - 1U) / 64U);
	tseg1 = (uint16_t)(seg1 - 1U);
	tseg2 = (uint16_t)(timing->phase_seg2 - 1U);
	sjw = (uint16_t)(timing->sjw - 1U);
	CAN_setBitTiming(base, prescaler, extension, tseg1, tseg2, sjw);
	return 0;
}

static void g32r5_can_apply_test(uint32_t base, can_mode_t mode)
{
	uint16_t test = 0U;

	if ((mode & CAN_MODE_LOOPBACK) != 0) {
		test |= CAN_TEST_LBEN;
	}
	if ((mode & CAN_MODE_LISTENONLY) != 0) {
		test |= CAN_TEST_MUTEEN;
	}

	if (test != 0U) {
		CAN_enableTestMode(base, test);
	} else {
		CAN_disableTestMode(base);
	}
}

static enum can_state g32r5_can_state_from_flags(uint32_t flags)
{
	if ((flags & CAN_STATUS_BUS_OFF) != 0U) {
		return CAN_STATE_BUS_OFF;
	}
	if ((flags & CAN_STATUS_EPFLG) != 0U) {
		return CAN_STATE_ERROR_PASSIVE;
	}
	if ((flags & CAN_STATUS_EWFLG) != 0U) {
		return CAN_STATE_ERROR_WARNING;
	}
	return CAN_STATE_ERROR_ACTIVE;
}

static void g32r5_can_report_state(const struct device *dev, enum can_state state)
{
	struct g32r5_can_data *data = dev->data;
	struct can_bus_err_cnt err = {0};
	uint32_t rx = 0U;
	uint32_t tx = 0U;

	if (state == data->last_state) {
		return;
	}
	data->last_state = state;
	CAN_getErrorCount(((const struct g32r5_can_config *)dev->config)->base, &rx, &tx);
	err.rx_err_cnt = (uint8_t)MIN(rx, 255U);
	err.tx_err_cnt = (uint8_t)MIN(tx, 255U);
	can_fire_state_change_callbacks(dev, state, err);
}

static void g32r5_can_isr(const struct device *dev)
{
	const struct g32r5_can_config *cfg = dev->config;
	struct g32r5_can_data *data = dev->data;
	unsigned int key;
	int spins = 0;

	while (spins++ < 40) {
		uint32_t cause;
		can_rx_callback_t rx_cb = NULL;
		void *rx_user = NULL;
		struct can_frame rx_frame;
		can_tx_callback_t tx_cb = NULL;
		void *tx_user = NULL;
		int tx_err = 0;

		key = irq_lock();
		cause = CAN_getInterruptCause(cfg->base) & 0xFFFFU;
		if (cause == 0U) {
			/*
			 * CANINT0FLG stays set after the interrupt register drains.
			 * That flag is the NVIC source, so leave it set and the
			 * next frame never raises the line.
			 */
			CAN_clearGlobalInterruptStatus(cfg->base, CAN_GLOBAL_INT_CANINT0);
			irq_unlock(key);
			break;
		}

		if (cause == CAN_INT_INT0ID_STATUS) {
			uint32_t flags = CAN_getStatus(cfg->base);
			enum can_state state = g32r5_can_state_from_flags(flags);
			bool notify = data->common.started;

			CAN_clearInterruptStatus(cfg->base, CAN_INT_INT0ID_STATUS);
			irq_unlock(key);
			if (notify) {
				g32r5_can_report_state(dev, state);
			}
			continue;
		}

		if ((cause == G32R5_CAN_TX_OBJ) && data->tx_busy) {
			g32r5_can_clear_mbox_int(cfg->base, cause);
			tx_cb = data->tx_cb;
			tx_user = data->tx_user;
			data->tx_cb = NULL;
			data->tx_user = NULL;
			data->tx_busy = false;
		} else if ((cause >= 1U) && (cause <= G32R5_CAN_RX_SLOTS) &&
			   data->rx[cause - 1U].used) {
			CAN_MsgFrameType type = CAN_MSG_FRAME_STD;
			uint32_t id = 0U;
			uint8_t payload[8] = {0};
			uint16_t ctrl;

			if (CAN_readMessageWithID(cfg->base, cause, &type, &id, payload)) {
				ctrl = HWREGH(cfg->base + CAN_O_IF2MCTRL);
				memset(&rx_frame, 0, sizeof(rx_frame));
				rx_frame.id = id;
				rx_frame.dlc = (uint8_t)(ctrl & CAN_IF2MCTRL_DLCCFG_M);
				if (type == CAN_MSG_FRAME_EXT) {
					rx_frame.flags |= CAN_FRAME_IDE;
				}
				if ((ctrl & CAN_IF2MCTRL_REMEN) != 0U) {
					rx_frame.flags |= CAN_FRAME_RTR;
				} else {
					uint8_t nbytes = can_dlc_to_bytes(rx_frame.dlc);

					if (nbytes > 8U) {
						nbytes = 8U;
					}
					memcpy(rx_frame.data, payload, nbytes);
				}
				rx_cb = data->rx[cause - 1U].cb;
				rx_user = data->rx[cause - 1U].user;
			}
			g32r5_can_clear_mbox_int(cfg->base, cause);
		} else {
			g32r5_can_clear_mbox_int(cfg->base, cause);
		}
		irq_unlock(key);

		if (tx_cb != NULL) {
			tx_cb(dev, tx_err, tx_user);
		}
		if (rx_cb != NULL) {
			rx_cb(dev, &rx_frame, rx_user);
		}
	}
}

static int g32r5_can_get_capabilities(const struct device *dev, can_mode_t *cap)
{
	ARG_UNUSED(dev);
	*cap = CAN_MODE_NORMAL | CAN_MODE_LOOPBACK | CAN_MODE_LISTENONLY | CAN_MODE_ONE_SHOT;
	return 0;
}

static int g32r5_can_start(const struct device *dev)
{
	const struct g32r5_can_config *cfg = dev->config;
	struct g32r5_can_data *data = dev->data;
	unsigned int key;

	k_mutex_lock(&data->lock, K_FOREVER);
	if (data->common.started) {
		k_mutex_unlock(&data->lock);
		return -EALREADY;
	}

	key = irq_lock();
	g32r5_can_apply_test(cfg->base, data->common.mode);
	if ((data->common.mode & CAN_MODE_ONE_SHOT) != 0) {
		CAN_disableRetry(cfg->base);
	} else {
		CAN_enableRetry(cfg->base);
	}
	CAN_enableInterrupt(cfg->base, CAN_INT_IE0 | CAN_INT_ERROR | CAN_INT_STATUS);
	CAN_startModule(cfg->base);
	data->common.started = true;
	data->last_state = CAN_STATE_STOPPED;
	irq_unlock(key);
	k_mutex_unlock(&data->lock);
	g32r5_can_report_state(dev, CAN_STATE_ERROR_ACTIVE);
	return 0;
}

static int g32r5_can_stop(const struct device *dev)
{
	const struct g32r5_can_config *cfg = dev->config;
	struct g32r5_can_data *data = dev->data;
	can_tx_callback_t tx_cb;
	void *tx_user;
	unsigned int key;

	k_mutex_lock(&data->lock, K_FOREVER);
	if (!data->common.started) {
		k_mutex_unlock(&data->lock);
		return -EALREADY;
	}

	key = irq_lock();
	CAN_disableInterrupt(cfg->base, CAN_INT_IE0 | CAN_INT_ERROR | CAN_INT_STATUS);
	HWREGH(cfg->base + CAN_O_CTRL) |= CAN_CTRL_INIT;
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
	g32r5_can_report_state(dev, CAN_STATE_STOPPED);
	return 0;
}

static int g32r5_can_set_mode(const struct device *dev, can_mode_t mode)
{
	struct g32r5_can_data *data = dev->data;
	can_mode_t allowed = CAN_MODE_LOOPBACK | CAN_MODE_LISTENONLY | CAN_MODE_ONE_SHOT;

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

static int g32r5_can_set_timing(const struct device *dev, const struct can_timing *timing)
{
	const struct g32r5_can_config *cfg = dev->config;
	struct g32r5_can_data *data = dev->data;
	int ret;

	k_mutex_lock(&data->lock, K_FOREVER);
	if (data->common.started) {
		k_mutex_unlock(&data->lock);
		return -EBUSY;
	}
	ret = g32r5_can_apply_timing(cfg->base, timing);
	k_mutex_unlock(&data->lock);
	return ret;
}

static int g32r5_can_send(const struct device *dev, const struct can_frame *frame,
			  k_timeout_t timeout, can_tx_callback_t callback, void *user_data)
{
	const struct g32r5_can_config *cfg = dev->config;
	struct g32r5_can_data *data = dev->data;
	CAN_MsgFrameType type;
	CAN_MsgObjType obj;
	uint32_t id;
	uint16_t len;
	unsigned int key;
	int ret = 0;

	ARG_UNUSED(timeout);

	if (frame == NULL) {
		return -EINVAL;
	}
	if ((frame->flags & (CAN_FRAME_FDF | CAN_FRAME_BRS)) != 0) {
		return -ENOTSUP;
	}
	if (frame->dlc > CAN_MAX_DLC) {
		return -EINVAL;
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
	irq_unlock(key);

	type = ((frame->flags & CAN_FRAME_IDE) != 0) ? CAN_MSG_FRAME_EXT : CAN_MSG_FRAME_STD;
	obj = ((frame->flags & CAN_FRAME_RTR) != 0) ? CAN_MSG_OBJ_TYPE_TX_REMOTE
						     : CAN_MSG_OBJ_TYPE_TX;
	id = (type == CAN_MSG_FRAME_EXT) ? (frame->id & CAN_EXT_ID_MASK)
					 : (frame->id & CAN_STD_ID_MASK);
	len = can_dlc_to_bytes(frame->dlc);

	CAN_clearMessage(cfg->base, G32R5_CAN_TX_OBJ);
	g32r5_can_if1_wait(cfg->base);
	CAN_setupMessageObject(cfg->base, G32R5_CAN_TX_OBJ, id, type, obj, 0U,
			       CAN_MSG_OBJ_TX_INT_ENABLE, len);
	g32r5_can_if1_wait(cfg->base);
	if (obj == CAN_MSG_OBJ_TYPE_TX_REMOTE) {
		CAN_sendRemoteRequestMessage(cfg->base, G32R5_CAN_TX_OBJ);
	} else {
		g32r5_can_commit_tx(cfg->base, G32R5_CAN_TX_OBJ, frame->data, len);
	}
	g32r5_can_if1_wait(cfg->base);
	k_mutex_unlock(&data->lock);
	return ret;
}

static int g32r5_can_add_rx_filter(const struct device *dev, can_rx_callback_t callback,
				   void *user_data, const struct can_filter *filter)
{
	const struct g32r5_can_config *cfg = dev->config;
	struct g32r5_can_data *data = dev->data;
	CAN_MsgFrameType type;
	uint32_t id;
	uint32_t mask;
	uint32_t flags;
	unsigned int key;
	int slot = -ENOSPC;
	int i;

	if ((callback == NULL) || (filter == NULL)) {
		return -EINVAL;
	}

	k_mutex_lock(&data->lock, K_FOREVER);
	for (i = 0; i < (int)G32R5_CAN_RX_SLOTS; i++) {
		if (!data->rx[i].used) {
			slot = i;
			break;
		}
	}
	if (slot < 0) {
		k_mutex_unlock(&data->lock);
		return -ENOSPC;
	}

	if ((filter->flags & CAN_FILTER_IDE) != 0) {
		type = CAN_MSG_FRAME_EXT;
		id = filter->id & CAN_EXT_ID_MASK;
		mask = filter->mask & CAN_EXT_ID_MASK;
	} else {
		type = CAN_MSG_FRAME_STD;
		id = filter->id & CAN_STD_ID_MASK;
		mask = filter->mask & CAN_STD_ID_MASK;
	}
	flags = CAN_MSG_OBJ_RX_INT_ENABLE | CAN_MSG_OBJ_USE_ID_FILTER |
		CAN_MSG_OBJ_USE_EXT_FILTER;

	key = irq_lock();
	CAN_setupMessageObject(cfg->base, (uint32_t)slot + 1U, id, type, CAN_MSG_OBJ_TYPE_RX,
			       mask, flags, 8U);
	g32r5_can_if1_wait(cfg->base);
	data->rx[slot].cb = callback;
	data->rx[slot].user = user_data;
	data->rx[slot].used = true;
	irq_unlock(key);
	k_mutex_unlock(&data->lock);
	return slot;
}

static void g32r5_can_remove_rx_filter(const struct device *dev, int filter_id)
{
	const struct g32r5_can_config *cfg = dev->config;
	struct g32r5_can_data *data = dev->data;
	unsigned int key;

	if ((filter_id < 0) || (filter_id >= (int)G32R5_CAN_RX_SLOTS)) {
		return;
	}

	k_mutex_lock(&data->lock, K_FOREVER);
	key = irq_lock();
	if (data->rx[filter_id].used) {
		CAN_disableMessageObject(cfg->base, (uint32_t)filter_id + 1U);
		data->rx[filter_id].used = false;
		data->rx[filter_id].cb = NULL;
		data->rx[filter_id].user = NULL;
	}
	irq_unlock(key);
	k_mutex_unlock(&data->lock);
}

static int g32r5_can_get_state(const struct device *dev, enum can_state *state,
			       struct can_bus_err_cnt *err_cnt)
{
	const struct g32r5_can_config *cfg = dev->config;
	struct g32r5_can_data *data = dev->data;
	uint32_t rx = 0U;
	uint32_t tx = 0U;

	if (!data->common.started) {
		if (state != NULL) {
			*state = CAN_STATE_STOPPED;
		}
		if (err_cnt != NULL) {
			err_cnt->rx_err_cnt = 0U;
			err_cnt->tx_err_cnt = 0U;
		}
		return 0;
	}

	if (state != NULL) {
		*state = g32r5_can_state_from_flags(CAN_getStatus(cfg->base));
	}
	if (err_cnt != NULL) {
		CAN_getErrorCount(cfg->base, &rx, &tx);
		err_cnt->rx_err_cnt = (uint8_t)MIN(rx, 255U);
		err_cnt->tx_err_cnt = (uint8_t)MIN(tx, 255U);
	}
	return 0;
}

static int g32r5_can_get_core_clock(const struct device *dev, uint32_t *rate)
{
	*rate = ((struct g32r5_can_data *)dev->data)->core_clock;
	return 0;
}

static int g32r5_can_get_max_filters(const struct device *dev, bool ide)
{
	ARG_UNUSED(dev);
	ARG_UNUSED(ide);
	return G32R5_CAN_RX_SLOTS;
}

static DEVICE_API(can, g32r5_can_api) = {
	.get_capabilities = g32r5_can_get_capabilities,
	.start = g32r5_can_start,
	.stop = g32r5_can_stop,
	.set_mode = g32r5_can_set_mode,
	.set_timing = g32r5_can_set_timing,
	.send = g32r5_can_send,
	.add_rx_filter = g32r5_can_add_rx_filter,
	.remove_rx_filter = g32r5_can_remove_rx_filter,
	.get_state = g32r5_can_get_state,
	.get_core_clock = g32r5_can_get_core_clock,
	.get_max_filters = g32r5_can_get_max_filters,
	.timing_min = {
		.sjw = 1,
		.prop_seg = 1,
		.phase_seg1 = 1,
		.phase_seg2 = 1,
		.prescaler = 1,
	},
	.timing_max = {
		.sjw = 4,
		.prop_seg = 8,
		.phase_seg1 = 8,
		.phase_seg2 = 8,
		.prescaler = 1024,
	},
};

static int g32r5_can_init(const struct device *dev)
{
	const struct g32r5_can_config *cfg = dev->config;
	struct g32r5_can_data *data = dev->data;
	const struct device *clk = DEVICE_DT_GET(DT_NODELABEL(sysclk));
	struct can_timing timing;
	int ret;

	if (!device_is_ready(clk)) {
		return -ENODEV;
	}

	k_mutex_init(&data->lock);
	sys_slist_init(&data->common.state_change_callbacks);
	data->common.started = false;
	data->common.mode = CAN_MODE_NORMAL;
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

	ret = g32r5_can_clock_on(cfg->base);
	if (ret < 0) {
		return ret;
	}
	k_busy_wait(1);

	CAN_initModule(cfg->base);
	/* SWRSTEN is a level reset on this block. initModule sets it and leaves
	 * it set, which holds the protocol engine. Clear it and keep INIT. */
	HWREGH(cfg->base + CAN_O_CTRL) &= (uint16_t)~CAN_CTRL_SWRSTEN;
	ret = can_calc_timing(dev, &timing, cfg->common.bitrate, cfg->common.sample_point);
	if (ret < 0) {
		return ret;
	}
	ret = g32r5_can_apply_timing(cfg->base, &timing);
	if (ret < 0) {
		return ret;
	}

	CAN_enableGlobalInterrupt(cfg->base, CAN_GLOBAL_INT_CANINT0);
	cfg->irq_config();
	return 0;
}

#define G32R5_CAN_INIT(inst)                                                                     \
	PINCTRL_DT_INST_DEFINE(inst);                                                            \
	static void g32r5_can_irq_##inst(void)                                                   \
	{                                                                                        \
		IRQ_CONNECT(DT_INST_IRQN(inst), DT_INST_IRQ(inst, priority), g32r5_can_isr,      \
			    DEVICE_DT_INST_GET(inst), 0);                                        \
		irq_enable(DT_INST_IRQN(inst));                                                  \
	}                                                                                        \
	static const struct g32r5_can_config g32r5_can_cfg_##inst = {                            \
		.common = CAN_DT_DRIVER_CONFIG_INST_GET(inst, 10000, 1000000),                   \
		.base = DT_INST_REG_ADDR(inst),                                                  \
		.clock_id = DT_INST_PROP(inst, clock_id),                                        \
		.pinctrl = PINCTRL_DT_INST_DEV_CONFIG_GET(inst),                                 \
		.irq_config = g32r5_can_irq_##inst,                                              \
	};                                                                                       \
	static struct g32r5_can_data g32r5_can_data_##inst;                                      \
	CAN_DEVICE_DT_INST_DEFINE(inst, g32r5_can_init, NULL, &g32r5_can_data_##inst,            \
				  &g32r5_can_cfg_##inst, POST_KERNEL, CONFIG_CAN_INIT_PRIORITY,  \
				  &g32r5_can_api);

DT_INST_FOREACH_STATUS_OKAY(G32R5_CAN_INIT)
