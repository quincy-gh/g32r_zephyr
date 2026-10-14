/*
 * Copyright (c) 2026, Quincy.W <wangqyfm@foxmail.com>
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * On-target ztest for the G32R502 CAN FD controller. Internal loopback
 * covers a classic frame and a CAN FD frame with bit-rate switch.
 * It does not measure the data-phase bit time.
 */

#include <stdint.h>
#include <string.h>

#include <zephyr/drivers/can.h>
#include <zephyr/kernel.h>
#include <zephyr/ztest.h>

static const struct device *const canfd = DEVICE_DT_GET(DT_NODELABEL(canfd));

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

static void loopback_once(const struct can_frame *tx, uint8_t filter_flags)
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
	filter_id = can_add_rx_filter(canfd, can_rx_cb, &rx, &filter);
	zassert_true(filter_id >= 0, "filter %d", filter_id);

	zassert_ok(can_send(canfd, tx, K_NO_WAIT, can_tx_cb, &txw));
	zassert_ok(k_sem_take(&txw.sem, K_MSEC(200)));
	zassert_equal(txw.error, 0, "tx err %d", txw.error);
	zassert_ok(k_sem_take(&rx.sem, K_MSEC(200)));
	zassert_equal(rx.calls, 1);
	zassert_equal(rx.frame.id, tx->id);
	zassert_equal(rx.frame.dlc, tx->dlc);
	zassert_equal(rx.frame.flags & (CAN_FRAME_IDE | CAN_FRAME_FDF | CAN_FRAME_BRS),
		      tx->flags & (CAN_FRAME_IDE | CAN_FRAME_FDF | CAN_FRAME_BRS));
	nbytes = can_dlc_to_bytes(tx->dlc);
	zassert_mem_equal(rx.frame.data, tx->data, nbytes);
	can_remove_rx_filter(canfd, filter_id);
}

ZTEST(g32r5_canfd, test_loopback)
{
	can_mode_t cap = 0;
	uint32_t rate = 0;
	struct can_frame classic = {
		.id = 0x321,
		.dlc = 4,
		.data = {0x11, 0x22, 0x33, 0x44},
	};
	struct can_frame fd = {
		.id = 0x45A,
		.flags = CAN_FRAME_FDF | CAN_FRAME_BRS,
		.dlc = can_bytes_to_dlc(20),
	};
	enum can_state state = CAN_STATE_STOPPED;
	int i;

	for (i = 0; i < 20; i++) {
		fd.data[i] = (uint8_t)(0xA0 + i);
	}

	zassert_true(device_is_ready(canfd));
	zassert_ok(can_get_capabilities(canfd, &cap));
	zassert_true((cap & (CAN_MODE_LOOPBACK | CAN_MODE_FD)) == (CAN_MODE_LOOPBACK | CAN_MODE_FD));
	zassert_ok(can_get_core_clock(canfd, &rate));
	zassert_true(rate > 0);
	TC_PRINT("canfd core clock %u\n", rate);

	zassert_ok(can_set_mode(canfd, CAN_MODE_LOOPBACK | CAN_MODE_FD));
	zassert_ok(can_set_bitrate(canfd, 500000));
	zassert_ok(can_set_bitrate_data(canfd, 2000000));
	zassert_ok(can_start(canfd));
	zassert_ok(can_get_state(canfd, &state, NULL));
	zassert_equal(state, CAN_STATE_ERROR_ACTIVE);

	loopback_once(&classic, 0);
	loopback_once(&fd, 0);
	zassert_ok(can_stop(canfd));
}

ZTEST_SUITE(g32r5_canfd, NULL, NULL, NULL, NULL, NULL);
