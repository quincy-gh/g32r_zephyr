# Copyright (c) 2026, Quincy.W <wangqyfm@foxmail.com>
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.20.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(g32r5_lvgl_benchmark)

# Panel device proven on the eval board. This app only swaps in the
# upstream benchmark sources.
set(PANEL_SRC ${CMAKE_CURRENT_SOURCE_DIR}/../lvgl_st7789/src)
set(LVGL_DIR ${ZEPHYR_LVGL_MODULE_DIR})

target_sources(app PRIVATE
	src/main.c
	${PANEL_SRC}/backlight.c
	${PANEL_SRC}/display_panel.c
	${LVGL_DIR}/demos/lv_demos.c
	${LVGL_DIR}/demos/benchmark/assets/img_benchmark_avatar.c
	${LVGL_DIR}/demos/benchmark/assets/img_benchmark_lvgl_logo_argb.c
	${LVGL_DIR}/demos/benchmark/assets/img_benchmark_lvgl_logo_rgb.c
	${LVGL_DIR}/demos/benchmark/lv_demo_benchmark.c
	${LVGL_DIR}/demos/widgets/assets/img_clothes.c
	${LVGL_DIR}/demos/widgets/assets/img_demo_widgets_avatar.c
	${LVGL_DIR}/demos/widgets/assets/img_demo_widgets_needle.c
	${LVGL_DIR}/demos/widgets/assets/img_lvgl_logo.c
	${LVGL_DIR}/demos/widgets/lv_demo_widgets.c
	${LVGL_DIR}/demos/widgets/lv_demo_widgets_analytics.c
	${LVGL_DIR}/demos/widgets/lv_demo_widgets_components.c
	${LVGL_DIR}/demos/widgets/lv_demo_widgets_profile.c
	${LVGL_DIR}/demos/widgets/lv_demo_widgets_shop.c
)

target_include_directories(app PRIVATE ${LVGL_DIR}/demos)
