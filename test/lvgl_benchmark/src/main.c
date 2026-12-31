/*
 * Copyright (c) 2026, Quincy.W <wangqyfm@foxmail.com>
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Upstream lv_demo_benchmark() on the G32R501 solo map.
 * Fonts and images stay in the 640 KiB flash. The LVGL pool is the
 * whole of SRAM3 (32 KiB). DTCM stays the kernel RAM, so the draw
 * buffer remains 1% of the frame. That is below LVGL's 10% hint and
 * the SPI link still dominates the frame time.
 */

#include <stdint.h>

#include <zephyr/device.h>
#include <zephyr/drivers/display.h>
#include <zephyr/kernel.h>
#include <lvgl.h>
#include <lvgl_zephyr.h>
#include <lv_demos.h>

int main(void)
{
	const struct device *display_dev = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));
	int ret;

	if (!device_is_ready(display_dev)) {
		printk("display not ready\n");
		return 0;
	}

	printk("bench: upstream demo  pool %u  SRAM3\n",
	       (unsigned int)CONFIG_LV_Z_MEM_POOL_SIZE);

	lvgl_lock();
	lv_demo_benchmark();
	lv_timer_handler();
	lvgl_unlock();

	ret = display_blanking_off(display_dev);
	printk("bench: blanking %d\n", ret);

	while (1) {
		uint32_t sleep_ms;

		lvgl_lock();
		sleep_ms = lv_timer_handler();
		lvgl_unlock();
		k_msleep(sleep_ms);
	}

	return 0;
}
