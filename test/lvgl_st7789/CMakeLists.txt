# Copyright (c) 2026, Quincy.W <wangqyfm@foxmail.com>
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.20.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(g32r5_lvgl_st7789)

# Backlight and the panel display device are local. The stock ST7789
# driver does not match the chip-select framing in spi_ex8_st7789.
target_sources(app PRIVATE
	src/main.c
	src/backlight.c
	src/display_panel.c
)
