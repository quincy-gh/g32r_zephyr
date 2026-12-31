/*
 * Copyright (c) 2026, Quincy.W <wangqyfm@foxmail.com>
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * White screen, black label. The default LVGL theme does not fit in the
 * G32R501 SRAM budget, so the colors are set on the two objects directly.
 */

#include <stdio.h>

#include <zephyr/device.h>
#include <zephyr/drivers/display.h>
#include <zephyr/kernel.h>
#include <lvgl.h>

int main(void)
{
	const struct device *display_dev = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));
	lv_obj_t *title;
	lv_obj_t *count_label;
	char count_str[11];
	uint32_t count = 0U;
	int ret;

	if (!device_is_ready(display_dev)) {
		printk("display not ready\n");
		return 0;
	}

	lv_obj_set_style_bg_color(lv_screen_active(), lv_color_hex(0xFFFFFF), LV_PART_MAIN);
	lv_obj_set_style_bg_opa(lv_screen_active(), LV_OPA_COVER, LV_PART_MAIN);

	title = lv_label_create(lv_screen_active());
	lv_obj_set_style_text_color(title, lv_color_hex(0x000000), LV_PART_MAIN);
	lv_label_set_text(title, "Hello ST7789");
	lv_obj_align(title, LV_ALIGN_CENTER, 0, -16);

	count_label = lv_label_create(lv_screen_active());
	lv_obj_set_style_text_color(count_label, lv_color_hex(0x000000), LV_PART_MAIN);
	lv_label_set_text(count_label, "0");
	lv_obj_align(count_label, LV_ALIGN_CENTER, 0, 16);

	lv_timer_handler();
	ret = display_blanking_off(display_dev);
	printk("lvgl blanking %d\n", ret);

	while (1) {
		if ((count % 100U) == 0U) {
			snprintf(count_str, sizeof(count_str), "%u", (unsigned int)(count / 100U));
			lv_label_set_text(count_label, count_str);
		}
		lv_timer_handler();
		count++;
		k_msleep(10);
	}

	return 0;
}
