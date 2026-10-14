/*
 * Copyright (c) 2026, Quincy.W <wangqyfm@foxmail.com>
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * On-target ztest for the G32R5 classic CAN driver. CAN_MODE_LOOPBACK
 * closes the controller internally, so the suite does not need a
 * transceiver or a second board. It does not measure the bit time.
 */

#include <stdint.h>
#include <string.h>

#include <zephyr/drivers/can.h>
#include <zephyr/kernel.h>
#include <zephyr/ztest.h>

static const struct device *const cana = DEVICE_DT_GET(DT_NODELABEL(cana));

#if DT_NODE_EXISTS(DT_NODELABEL(canb)) && DT_NODE_HAS_STATUS(DT_NODELABEL(canb), okay)
static const struct device *const canb = DEVICE_DT_GET(DT_NODELABEL(canb));
#endif

struct can_rx_capture {
	struct k_sem sem;
	struct can_frame frame;
	int calls;
};

struct can_tx_wait {
	struct k_sem sem;
	int error;
};

static void can_tx_cb(const struct device *dev, int error, void *user_data)
{
	struct can_tx_wait *wait = user_data;

	ARG_UNUSED(dev);
	wait->error = error;
	k_sem_give(&wait->sem);
}

static void can_rx_cb(const struct device *dev, struct can_frame *frame, void *user_data)
{
	struct can_rx_capture *rx = user_data;

	ARG_UNUSED(dev);
	rx->frame = *frame;
	rx->calls++;
	k_sem_give(&rx->sem);
}

static void loopback_once(const struct device *can, const struct can_frame *tx, uint8_t filter_flags)
{
	struct can_rx_capture rx = {0};
	struct can_tx_wait txw = {.error = -EIO};
	struct can_filter filter = {
		.id = tx->id,
		.mask = ((tx->flags & CAN_FRAME_IDE) != 0) ? CAN_EXT_ID_MASK : CAN_STD_ID_MASK,
		.flags = filter_flags,
	};
	int filter_id;
	uint8_t nbytes;

	k_sem_init(&rx.sem, 0, 1);
	k_sem_init(&txw.sem, 0, 1);
	filter_id = can_add_rx_filter(can, can_rx_cb, &rx, &filter);
	zassert_true(filter_id >= 0, "filter %d", filter_id);

	zassert_ok(can_send(can, tx, K_NO_WAIT, can_tx_cb, &txw));
	zassert_ok(k_sem_take(&txw.sem, K_MSEC(100)));
	zassert_equal(txw.error, 0, "tx err %d", txw.error);
	zassert_ok(k_sem_take(&rx.sem, K_MSEC(100)));
	zassert_equal(rx.calls, 1);
	zassert_equal(rx.frame.id, tx->id);
	zassert_equal(rx.frame.dlc, tx->dlc);
	zassert_equal(rx.frame.flags & (CAN_FRAME_IDE | CAN_FRAME_RTR | CAN_FRAME_FDF),
		      tx->flags & (CAN_FRAME_IDE | CAN_FRAME_RTR | CAN_FRAME_FDF));
	nbytes = can_dlc_to_bytes(tx->dlc);
	if ((tx->flags & CAN_FRAME_RTR) == 0) {
		zassert_mem_equal(rx.frame.data, tx->data, nbytes);
	}
	can_remove_rx_filter(can, filter_id);
}

static void test_controller(const struct device *can)
{
	can_mode_t cap = 0;
	uint32_t rate = 0;
	struct can_frame std = {
		.id = 0x123,
		.dlc = 8,
		.data = {0x10, 0x32, 0x54, 0x76, 0x98, 0xBA, 0xDC, 0xFE},
	};
	struct can_frame ext = {
		.id = 0x18FF50E5,
		.flags = CAN_FRAME_IDE,
		.dlc = 2,
		.data = {0xA5, 0x5A},
	};
	struct can_frame fd = {
		.flags = CAN_FRAME_FDF,
		.dlc = 9,
	};
	enum can_state state = CAN_STATE_ERROR_ACTIVE;

	zassert_true(device_is_ready(can));
	zassert_ok(can_get_capabilities(can, &cap));
	zassert_true((cap & CAN_MODE_LOOPBACK) != 0);
	zassert_false((cap & CAN_MODE_FD) != 0);
	zassert_ok(can_get_core_clock(can, &rate));
	zassert_true(rate > 0);

	zassert_equal(can_send(can, &std, K_NO_WAIT, NULL, NULL), -ENETDOWN);
	zassert_ok(can_set_mode(can, CAN_MODE_LOOPBACK));
	zassert_equal(can_set_mode(can, CAN_MODE_FD), -ENOTSUP);
	zassert_ok(can_set_bitrate(can, 500000));
	zassert_ok(can_start(can));
	zassert_equal(can_set_mode(can, CAN_MODE_NORMAL), -EBUSY);
	zassert_ok(can_get_state(can, &state, NULL));
	zassert_equal(state, CAN_STATE_ERROR_ACTIVE);
	zassert_equal(can_send(can, &fd, K_NO_WAIT, NULL, NULL), -ENOTSUP);

	loopback_once(can, &std, 0);
	loopback_once(can, &ext, CAN_FILTER_IDE);
	zassert_ok(can_stop(can));
	zassert_ok(can_get_state(can, &state, NULL));
	zassert_equal(state, CAN_STATE_STOPPED);
}

ZTEST(g32r5_can, test_cana_loopback)
{
	test_controller(cana);
}

#if DT_NODE_EXISTS(DT_NODELABEL(canb)) && DT_NODE_HAS_STATUS(DT_NODELABEL(canb), okay)
ZTEST(g32r5_can, test_canb_loopback)
{
	test_controller(canb);
}
#endif

ZTEST_SUITE(g32r5_can, NULL, NULL, NULL, NULL, NULL);
