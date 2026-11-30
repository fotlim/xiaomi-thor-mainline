#!/usr/bin/env python3
# mk_panel_driver.py: 生成 drm panel 驱动源码（把 out/panel-xiaomi-l138-cmds.h 的数组嵌进来），
# 写进内核树，并加好 Kconfig / Makefile 条目。
import os, re

K = '/mnt/f/thor/work/kernels/linux-6.14'
HDR = '/mnt/f/thor/work/dts-mainline/out/panel-xiaomi-l138-cmds.h'
DST = os.path.join(K, 'drivers/gpu/drm/panel/panel-xiaomi-l138-0c-0a.c')

arr = open(HDR, encoding='utf-8').read()
# 只取数组定义部分
m = re.search(r'static const u8 l138_on_cmd\[\].*?^\};', arr, re.S | re.M)
on_arr = m.group(0) if m else ''
m = re.search(r'static const u8 l138_off_cmd\[\].*?^\};', arr, re.S | re.M)
off_arr = m.group(0) if m else ''
assert on_arr and off_arr, '数组没抽出来'

TEMPLATE = r'''// SPDX-License-Identifier: GPL-2.0-only
/*
 * Xiaomi 12S Ultra (thor) main panel driver
 *
 * Panel: "xiaomi 38 0c 0a cmd mode dsc dsi panel"
 *   1440x3200 AMOLED, 4-lane DSI, command mode + DSC
 *
 * 初始化和 vendor 一致：vendor 的 qcom,mdss-dsi-on-command 是 7 字节头 + payload：
 *   [dtype][last][vc][ack][wait_ms][0][len] + payload[len]
 * 数组由 scripts/gen_panel_cmds.py 从手机 live DT 自动生成，别手改。
 *
 * 注意：
 *  - 面板的三个电源（vci 3.0V / vddio 1.8V / vddd 1.5V）使能脚在 tlmm GPIO 上，
 *    主线拿不到 tlmm，所以 DTS 里它们都是 regulator-boot-on + always-on，驱动只管 enable/disable。
 *  - reset 脚同样是 tlmm GPIO，DTS 里不给（只能假设 bootloader 已经释放复位）。
 */

#include <linux/backlight.h>
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/regulator/consumer.h>

#include <video/mipi_display.h>

#include <drm/display/drm_dsc.h>
#include <drm/display/drm_dsc_helper.h>
#include <drm/drm_mipi_dsi.h>
#include <drm/drm_panel.h>
#include <drm/drm_probe_helper.h>

struct l138_panel {
	struct drm_panel panel;
	struct mipi_dsi_device *dsi;
	struct regulator_bulk_data supplies[3];
	struct gpio_desc *reset_gpio;
	struct drm_dsc_config dsc;
};

static inline struct l138_panel *to_l138(struct drm_panel *panel)
{
	return container_of(panel, struct l138_panel, panel);
}

/* ==== 自动生成的 init / off 命令 ==== */
__ON_ARRAY__

__OFF_ARRAY__

static int l138_send_cmds(struct l138_panel *ctx, const u8 *buf, size_t len)
{
	size_t i = 0;

	while (i + 7 <= len) {
		u8 dtype = buf[i];
		u8 wait = buf[i + 4];
		u8 plen = buf[i + 6];
		const u8 *payload = &buf[i + 7];
		int ret;

		if (i + 7 + plen > len)
			return -EINVAL;

		switch (dtype) {
		case 0x05:	/* DCS short write, no parameter */
		case 0x15:	/* DCS short write, one parameter */
		case 0x39:	/* DCS long write */
			ret = mipi_dsi_dcs_write_buffer(ctx->dsi, payload, plen);
			break;
		default:
			ret = mipi_dsi_generic_write(ctx->dsi, payload, plen);
			break;
		}
		if (ret < 0)
			return ret;

		if (wait)
			msleep(wait);

		i += 7 + plen;
	}

	return 0;
}

static int l138_prepare(struct drm_panel *panel)
{
	struct l138_panel *ctx = to_l138(panel);
	int ret;

	ret = regulator_bulk_enable(ARRAY_SIZE(ctx->supplies), ctx->supplies);
	if (ret < 0)
		return ret;

	usleep_range(5000, 6000);

	if (ctx->reset_gpio) {
		gpiod_set_value(ctx->reset_gpio, 0);
		usleep_range(9000, 10000);
		gpiod_set_value(ctx->reset_gpio, 1);
		usleep_range(1000, 2000);
		gpiod_set_value(ctx->reset_gpio, 0);
		usleep_range(9000, 10000);
	}

	/*
	 * vendor 的 init 数组第一包是 10bpc 的 PPS（0x9e + 128 字节）；
	 * 主线 msm 只支持 8bpc，所以这里丢掉 vendor 的 PPS，
	 * 改用按 ctx->dsc 生成的 PPS，然后发剩下的 init 命令。
	 */
	{
		struct drm_dsc_picture_parameter_set pps;
		int ret2;

		drm_dsc_pps_payload_pack(&pps, &ctx->dsc);
		ret2 = mipi_dsi_picture_parameter_set(ctx->dsi, &pps);
		if (ret2 < 0)
			dev_err(&ctx->dsi->dev, "PPS failed: %d\n", ret2);

		/* 关键：告诉面板"接下来是 DSC 压缩流"（vendor 的内核也是单独发这条） */
		ret2 = mipi_dsi_compression_mode_ext(ctx->dsi, true,
						     MIPI_DSI_COMPRESSION_DSC, 0);
		if (ret2 < 0)
			dev_err(&ctx->dsi->dev, "compression mode failed: %d\n", ret2);
	}

	ret = l138_send_cmds(ctx, l138_on_cmd + 7 + 129,
			     sizeof(l138_on_cmd) - 7 - 129);
	if (ret < 0)
		goto err;

	return 0;

err:
	regulator_bulk_disable(ARRAY_SIZE(ctx->supplies), ctx->supplies);
	return ret;
}

static int l138_unprepare(struct drm_panel *panel)
{
	struct l138_panel *ctx = to_l138(panel);

	l138_send_cmds(ctx, l138_off_cmd, sizeof(l138_off_cmd));
	msleep(120);

	if (ctx->reset_gpio)
		gpiod_set_value(ctx->reset_gpio, 1);

	regulator_bulk_disable(ARRAY_SIZE(ctx->supplies), ctx->supplies);

	return 0;
}

static const struct drm_display_mode l138_mode = {
	/* (1440+32+16+32) * (3200+24+8+24) * 60 / 1000 */
	.clock = 296832,
	.hdisplay = 1440,
	.hsync_start = 1440 + 32,
	.hsync_end = 1440 + 32 + 16,
	.htotal = 1440 + 32 + 16 + 32,
	.vdisplay = 3200,
	.vsync_start = 3200 + 24,
	.vsync_end = 3200 + 24 + 8,
	.vtotal = 3200 + 24 + 8 + 24,
	.width_mm = 70,
	.height_mm = 156,
	.type = DRM_MODE_TYPE_DRIVER | DRM_MODE_TYPE_PREFERRED,
};

static int l138_get_modes(struct drm_panel *panel, struct drm_connector *connector)
{
	return drm_connector_helper_get_modes_fixed(connector, &l138_mode);
}

static int l138_backlight_update(struct backlight_device *bl)
{
	struct mipi_dsi_device *dsi = bl_get_data(bl);
	u16 brightness = backlight_get_brightness(bl);

	return mipi_dsi_dcs_set_display_brightness_large(dsi, brightness);
}

static const struct backlight_ops l138_backlight_ops = {
	.update_status = l138_backlight_update,
};

static int l138_backlight_init(struct l138_panel *ctx)
{
	struct device *dev = &ctx->dsi->dev;
	const struct backlight_properties props = {
		.type = BACKLIGHT_PLATFORM,
		.brightness = 0x7ff / 2,
		.max_brightness = 0x7ff,
	};

	ctx->panel.backlight = devm_backlight_device_register(dev, dev_name(dev), dev,
							      ctx->dsi,
							      &l138_backlight_ops, &props);
	if (IS_ERR(ctx->panel.backlight))
		return dev_err_probe(dev, PTR_ERR(ctx->panel.backlight),
				     "backlight register failed\n");

	return 0;
}

static const struct drm_panel_funcs l138_funcs = {
	.prepare = l138_prepare,
	.unprepare = l138_unprepare,
	.get_modes = l138_get_modes,
};

static int l138_probe(struct mipi_dsi_device *dsi)
{
	struct device *dev = &dsi->dev;
	struct l138_panel *ctx;
	int ret;

	ctx = devm_kzalloc(dev, sizeof(*ctx), GFP_KERNEL);
	if (!ctx)
		return -ENOMEM;

	ctx->dsi = dsi;

	ctx->supplies[0].supply = "vci";
	ctx->supplies[1].supply = "vddio";
	ctx->supplies[2].supply = "vddd";
	ret = devm_regulator_bulk_get(dev, ARRAY_SIZE(ctx->supplies), ctx->supplies);
	if (ret < 0)
		return dev_err_probe(dev, ret, "failed to get regulators\n");

	ctx->reset_gpio = devm_gpiod_get_optional(dev, "reset", GPIOD_OUT_HIGH);
	if (IS_ERR(ctx->reset_gpio))
		return dev_err_probe(dev, PTR_ERR(ctx->reset_gpio), "no reset gpio\n");

	/* DSC: 8bpc -> 8bpp（主线只支持 8bpc；面板 PPS 也按 8bpc 生成，几何用 PPS 里的 720x25）*/
	ctx->dsc.dsc_version_major = 1;
	ctx->dsc.dsc_version_minor = 1;
	/*
	 * slice 几何来自 vendor 真正发出去的 PPS（init 数组第一包 0x9e 那 128 字节），
	 * 不是 DT 里 qcom,mdss-dsc-slice-* 的"默认值"：
	 *   PPS10-11 = 0x0019 = 25   -> slice_height
	 *   PPS12-13 = 0x02d0 = 720  -> slice_width
	 *   PPS14-15 = 0x02d0 = 720  -> chunk_size = 720*8bpp/8 ✓
	 *   PPS3 = 0xab -> line_buf_depth 11, bits_per_component 10
	 *   PPS4 = 0x30 -> convert_rgb=1, block_pred=1
	 *   PPS5 = 0x80 -> bits_per_pixel = 8.0
	 * （DT 里写的 360x8/4 片是错的，实测按那个编码 → 面板显示 4 条竖带 + 噪声）
	 */
	ctx->dsc.slice_height = 25;
	ctx->dsc.slice_width = 720;
	ctx->dsc.slice_count = 2;
	ctx->dsc.line_buf_depth = 11;
	ctx->dsc.bits_per_component = 8;
	ctx->dsc.bits_per_pixel = 8 << 4;
	ctx->dsc.block_pred_enable = true;
	ctx->dsc.pic_width = 1440;
	ctx->dsc.pic_height = 3200;
	ctx->dsc.convert_rgb = true;
	dsi->dsc = &ctx->dsc;

	/* 试 video mode：cmd mode 的 HS 路径在主线上一直起不来，video 路径是主线最成熟的 */
	dsi->mode_flags = MIPI_DSI_MODE_VIDEO | MIPI_DSI_MODE_VIDEO_BURST | MIPI_DSI_MODE_LPM;
	dsi->format = MIPI_DSI_FMT_RGB888;
	dsi->lanes = 4;

	drm_panel_init(&ctx->panel, dev, &l138_funcs, DRM_MODE_CONNECTOR_DSI);
	ctx->panel.prepare_prev_first = true;

	ret = l138_backlight_init(ctx);
	if (ret)
		return ret;

	drm_panel_add(&ctx->panel);

	ret = mipi_dsi_attach(dsi);
	if (ret < 0) {
		drm_panel_remove(&ctx->panel);
		return ret;
	}

	dev_info(dev, "xiaomi l138 panel probed (1440x3200, DSC 10bpc/8bpp)\n");
	return 0;
}

static void l138_remove(struct mipi_dsi_device *dsi)
{
	struct l138_panel *ctx = mipi_dsi_get_drvdata(dsi);

	mipi_dsi_detach(dsi);
	drm_panel_remove(&ctx->panel);
}

static const struct of_device_id l138_of_match[] = {
	{ .compatible = "xiaomi,l1-38-0c-0a" },
	{ }
};
MODULE_DEVICE_TABLE(of, l138_of_match);

static struct mipi_dsi_driver l138_driver = {
	.probe = l138_probe,
	.remove = l138_remove,
	.driver = {
		.name = "panel-xiaomi-l138",
		.of_match_table = l138_of_match,
	},
};
module_mipi_dsi_driver(l138_driver);

MODULE_AUTHOR("thor mainline bringup");
MODULE_DESCRIPTION("Xiaomi 12S Ultra (thor) l138 1440x3200 DSC panel");
MODULE_LICENSE("GPL");
'''

src = TEMPLATE.replace('__ON_ARRAY__', on_arr).replace('__OFF_ARRAY__', off_arr)
open(DST, 'w', encoding='utf-8').write(src)
print('写出 %s（%d 字节）' % (DST, os.path.getsize(DST)))

# ==== Kconfig ====
kc = os.path.join(K, 'drivers/gpu/drm/panel/Kconfig')
s = open(kc, encoding='utf-8').read()
entry = '''
config DRM_PANEL_XIAOMI_L138
	tristate "Xiaomi l1-38-0c-0a panel (12S Ultra / thor)"
	depends on OF
	depends on DRM_MIPI_DSI
	depends on BACKLIGHT_CLASS_DEVICE
	help
	  Say Y here if you want to enable support for the Xiaomi 12S Ultra
	  (thor) AMOLED panel (1440x3200, command mode, DSC).
'''
if 'DRM_PANEL_XIAOMI_L138' not in s:
    # 插到 "endmenu" 前面
    idx = s.rfind('endmenu')
    s = s[:idx] + entry.lstrip('\n') + '\n' + s[idx:]
    open(kc, 'w', encoding='utf-8').write(s)
    print('Kconfig: 加好 DRM_PANEL_XIAOMI_L138')
else:
    print('Kconfig: 已存在')

# ==== Makefile ====
mk = os.path.join(K, 'drivers/gpu/drm/panel/Makefile')
s = open(mk, encoding='utf-8').read()
line = 'obj-$(CONFIG_DRM_PANEL_XIAOMI_L138) += panel-xiaomi-l138-0c-0a.o\n'
if 'panel-xiaomi-l138' not in s:
    s = s.rstrip('\n') + '\n' + line
    open(mk, 'w', encoding='utf-8').write(s)
    print('Makefile: 加好条目')
else:
    print('Makefile: 已存在')