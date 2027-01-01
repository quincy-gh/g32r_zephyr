/*
 * Copyright (c) 2026, Quincy.W <wangqyfm@foxmail.com>
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * ST7789 display device for the LVGL sample. The command sequence, SPI mode
 * and chip-select framing follow the G32R502 eval example spi_ex8_st7789:
 *
 *   POL0PHA1 (mode 1). COLMOD 0x05, 16-bit pixels, MADCTL 0x00.
 *   Each command is its own chip-select pulse. A parameter block is the
 *   next pulse. RAMWR keeps chip-select low across the command byte and
 *   the pixel bytes, and DC changes while chip-select is still low.
 *
 * Pixel bytes are RGB565, high byte first (PIXEL_FORMAT_RGB_565X), which
 * is the same order as SPI_transmit16Bits(0xF800) on the wire.
 */

#include <stdint.h>
#include <string.h>

#include <zephyr/device.h>
#include <zephyr/drivers/display.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/kernel.h>

#define PANEL_NODE DT_NODELABEL(atk_md0240)
#define PANEL_W    DT_PROP(PANEL_NODE, width)
#define PANEL_H    DT_PROP(PANEL_NODE, height)
/* SCLK = LSPCLK / 4, the fastest legal SPI divider (BRR = 3).
 * On this 501 board LSPCLK is 60 MHz, so the clock is 15 MHz.
 */
#define PANEL_HZ (DT_PROP(DT_NODELABEL(sysclk), clock_frequency) / \
		  DT_PROP(DT_NODELABEL(sysclk), apb_prescaler) / \
		  DT_PROP(DT_NODELABEL(sysclk), lsp_prescaler) / 4U)

#define ST7789_SLPOUT 0x11U
#define ST7789_DISPON 0x29U
#define ST7789_CASET  0x2AU
#define ST7789_RASET  0x2BU
#define ST7789_RAMWR  0x2CU
#define ST7789_MADCTL 0x36U
#define ST7789_COLMOD 0x3AU
#define ST7789_DISPOFF 0x28U

static const struct device *const spi = DEVICE_DT_GET(DT_NODELABEL(spia));
static const struct gpio_dt_spec dc = GPIO_DT_SPEC_GET(DT_NODELABEL(mipi_dbi_atk), dc_gpios);
static const struct gpio_dt_spec reset = GPIO_DT_SPEC_GET(DT_NODELABEL(mipi_dbi_atk), reset_gpios);

static struct spi_config spi_byte = {
	.frequency = PANEL_HZ,
	.operation = SPI_OP_MODE_CONTROLLER | SPI_WORD_SET(8) | SPI_MODE_CPHA,
	.cs = {
		.gpio = GPIO_DT_SPEC_GET_BY_IDX(DT_NODELABEL(spia), cs_gpios, 0),
		.delay = 1,
		.cs_is_gpio = true,
	},
};

static struct spi_config spi_hold = {
	.frequency = PANEL_HZ,
	.operation = SPI_OP_MODE_CONTROLLER | SPI_WORD_SET(8) | SPI_MODE_CPHA | SPI_HOLD_ON_CS,
	.cs = {
		.gpio = GPIO_DT_SPEC_GET_BY_IDX(DT_NODELABEL(spia), cs_gpios, 0),
		.delay = 1,
		.cs_is_gpio = true,
	},
};

static K_MUTEX_DEFINE(panel_lock);

static int panel_bytes(struct spi_config *cfg, bool is_data, const uint8_t *buf, size_t len)
{
	const struct spi_buf tx = {
		.buf = (void *)buf,
		.len = len,
	};
	const struct spi_buf_set txs = {
		.buffers = &tx,
		.count = 1,
	};
	int ret;

	ret = gpio_pin_set_dt(&dc, is_data ? 1 : 0);
	if (ret < 0) {
		return ret;
	}

	return spi_write(spi, cfg, &txs);
}

static int panel_cmd(uint8_t cmd, const uint8_t *data, size_t len)
{
	int ret;

	ret = panel_bytes(&spi_byte, false, &cmd, 1);
	if ((ret == 0) && (data != NULL) && (len > 0U)) {
		ret = panel_bytes(&spi_byte, true, data, len);
	}

	return ret;
}

static int panel_reset(void)
{
	int ret;

	ret = gpio_pin_configure_dt(&reset, GPIO_OUTPUT_INACTIVE);
	if (ret < 0) {
		return ret;
	}

	/* Active-low reset: logical 0 is released (high). */
	gpio_pin_set_dt(&reset, 0);
	k_msleep(1);
	gpio_pin_set_dt(&reset, 1);
	k_msleep(10);
	gpio_pin_set_dt(&reset, 0);
	k_msleep(120);
	return 0;
}

static int panel_hw_init(void)
{
	static const uint8_t porch[] = {0x0C, 0x0C, 0x00, 0x33, 0x33};
	static const uint8_t power_ctrl[] = {0xA4, 0xA1};
	static const uint8_t gamma_pos[] = {
		0xD0, 0x01, 0x08, 0x0F, 0x11, 0x2A, 0x36,
		0x55, 0x44, 0x3A, 0x0B, 0x06, 0x11, 0x20,
	};
	static const uint8_t gamma_neg[] = {
		0xD0, 0x02, 0x07, 0x0A, 0x0B, 0x18, 0x34,
		0x43, 0x4A, 0x2B, 0x1B, 0x1C, 0x22, 0x1F,
	};
	static const uint8_t colmod = 0x05;
	static const uint8_t gate = 0x35;
	static const uint8_t vcom = 0x28;
	static const uint8_t lcm = 0x2C;
	static const uint8_t vdv_vrh_en = 0x01;
	static const uint8_t vrhs = 0x0B;
	static const uint8_t vdvs = 0x20;
	static const uint8_t frame_rate = 0x0F;
	uint8_t madctl = DT_PROP(PANEL_NODE, mdac);
	int ret;

	ret = panel_reset();
	if (ret < 0) {
		return ret;
	}

	ret = panel_cmd(ST7789_SLPOUT, NULL, 0);
	if (ret < 0) {
		return ret;
	}
	k_msleep(120);

	ret = panel_cmd(ST7789_MADCTL, &madctl, 1);
	ret |= panel_cmd(ST7789_COLMOD, &colmod, 1);
	ret |= panel_cmd(0xB2, porch, sizeof(porch));
	ret |= panel_cmd(0xB7, &gate, 1);
	ret |= panel_cmd(0xBB, &vcom, 1);
	ret |= panel_cmd(0xC0, &lcm, 1);
	ret |= panel_cmd(0xC2, &vdv_vrh_en, 1);
	ret |= panel_cmd(0xC3, &vrhs, 1);
	ret |= panel_cmd(0xC4, &vdvs, 1);
	ret |= panel_cmd(0xC6, &frame_rate, 1);
	ret |= panel_cmd(0xD0, power_ctrl, sizeof(power_ctrl));
	ret |= panel_cmd(0xE0, gamma_pos, sizeof(gamma_pos));
	ret |= panel_cmd(0xE1, gamma_neg, sizeof(gamma_neg));
	ret |= panel_cmd(ST7789_DISPON, NULL, 0);
	return ret;
}

static int panel_window(uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
	uint8_t arg[4];
	uint16_t x1 = x + w - 1U;
	uint16_t y1 = y + h - 1U;
	int ret;

	arg[0] = (uint8_t)(x >> 8);
	arg[1] = (uint8_t)x;
	arg[2] = (uint8_t)(x1 >> 8);
	arg[3] = (uint8_t)x1;
	ret = panel_cmd(ST7789_CASET, arg, 4);
	arg[0] = (uint8_t)(y >> 8);
	arg[1] = (uint8_t)y;
	arg[2] = (uint8_t)(y1 >> 8);
	arg[3] = (uint8_t)y1;
	ret |= panel_cmd(ST7789_RASET, arg, 4);
	return ret;
}

static int panel_blanking_on(const struct device *dev)
{
	int ret;

	ARG_UNUSED(dev);
	k_mutex_lock(&panel_lock, K_FOREVER);
	ret = panel_cmd(ST7789_DISPOFF, NULL, 0);
	k_mutex_unlock(&panel_lock);
	return ret;
}

static int panel_blanking_off(const struct device *dev)
{
	int ret;

	ARG_UNUSED(dev);
	k_mutex_lock(&panel_lock, K_FOREVER);
	ret = panel_cmd(ST7789_DISPON, NULL, 0);
	k_mutex_unlock(&panel_lock);
	return ret;
}

static int panel_write(const struct device *dev, const uint16_t x, const uint16_t y,
		       const struct display_buffer_descriptor *desc, const void *buf)
{
	const uint8_t *src = buf;
	uint16_t pitch = desc->pitch != 0U ? desc->pitch : desc->width;
	uint16_t row;
	uint8_t cmd = ST7789_RAMWR;
	int ret;

	ARG_UNUSED(dev);

	if ((desc->width == 0U) || (desc->height == 0U) || (buf == NULL)) {
		return -EINVAL;
	}

	k_mutex_lock(&panel_lock, K_FOREVER);
	ret = panel_window(x, y, desc->width, desc->height);
	if (ret == 0) {
		ret = panel_bytes(&spi_hold, false, &cmd, 1);
	}
	for (row = 0U; (ret == 0) && (row < desc->height); row++) {
		ret = panel_bytes(&spi_hold, true, src, (size_t)desc->width * 2U);
		src += (size_t)pitch * 2U;
	}
	spi_release(spi, &spi_hold);
	k_mutex_unlock(&panel_lock);
	return ret;
}

static void panel_capabilities(const struct device *dev, struct display_capabilities *caps)
{
	ARG_UNUSED(dev);
	memset(caps, 0, sizeof(*caps));
	caps->x_resolution = PANEL_W;
	caps->y_resolution = PANEL_H;
	caps->supported_pixel_formats = PIXEL_FORMAT_RGB_565X;
	caps->current_pixel_format = PIXEL_FORMAT_RGB_565X;
	caps->current_orientation = DISPLAY_ORIENTATION_NORMAL;
}

static int panel_set_pixel_format(const struct device *dev, const enum display_pixel_format format)
{
	ARG_UNUSED(dev);
	return (format == PIXEL_FORMAT_RGB_565X) ? 0 : -ENOTSUP;
}

static int panel_init(const struct device *dev)
{
	int ret;

	ARG_UNUSED(dev);

	if (!device_is_ready(spi) || !gpio_is_ready_dt(&dc) || !gpio_is_ready_dt(&reset) ||
	    !gpio_is_ready_dt(&spi_byte.cs.gpio)) {
		printk("panel: spi or gpio not ready\n");
		return -ENODEV;
	}

	ret = gpio_pin_configure_dt(&dc, GPIO_OUTPUT_ACTIVE);
	if (ret < 0) {
		printk("panel: dc config %d\n", ret);
		return ret;
	}

	ret = panel_hw_init();
	printk("panel: init %d mode1 %u Hz %ux%u\n", ret, PANEL_HZ, PANEL_W, PANEL_H);
	return ret;
}

static DEVICE_API(display, panel_api) = {
	.blanking_on = panel_blanking_on,
	.blanking_off = panel_blanking_off,
	.write = panel_write,
	.get_capabilities = panel_capabilities,
	.set_pixel_format = panel_set_pixel_format,
};

DEVICE_DT_DEFINE(PANEL_NODE, panel_init, NULL, NULL, NULL, POST_KERNEL, CONFIG_DISPLAY_INIT_PRIORITY,
		 &panel_api);
