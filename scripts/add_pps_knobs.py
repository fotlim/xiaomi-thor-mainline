#!/usr/bin/env python3
# add_pps_knobs.py: 面板驱动加两个 DT 开关，方便扫 PPS/压缩模式
#   thor,vendor-pps   : 有则直接发 vendor 原始 PPS（init 数组第一包），不再自己生成
#   thor,no-comp-mode : 有则不发 DCS 0x07 (set compression mode)
K = '/mnt/f/thor/work/kernels/linux-6.14'
P = K + '/drivers/gpu/drm/panel/panel-xiaomi-l138-0c-0a.c'
s = open(P, encoding='utf-8').read()

old = '''	{
		struct drm_dsc_picture_parameter_set pps;
		int ret2;

		drm_dsc_pps_payload_pack(&pps, &ctx->dsc);
		ret2 = mipi_dsi_picture_parameter_set(ctx->dsi, &pps);
		if (ret2 < 0)
			dev_err(&ctx->dsi->dev, "PPS failed: %d\\n", ret2);

		/* 关键：告诉面板"接下来是 DSC 压缩流"（vendor 的内核也是单独发这条） */
		ret2 = mipi_dsi_compression_mode_ext(ctx->dsi, true,
						     MIPI_DSI_COMPRESSION_DSC, 0);
		if (ret2 < 0)
			dev_err(&ctx->dsi->dev, "compression mode failed: %d\\n", ret2);
	}
'''

new = '''	{
		struct device_node *pnp = ctx->dsi->dev.of_node;
		int ret2;

		if (pnp && of_property_read_bool(pnp, "thor,vendor-pps")) {
			/* 直接发 vendor 原始 PPS（init 数组第一包：7 字节头 + 0x9e + 128 字节）*/
			ret2 = l138_send_cmds(ctx, l138_on_cmd, 7 + 129);
			dev_info(&ctx->dsi->dev, "thor-pps: 使用 vendor 原始 PPS (%d)\\n", ret2);
		} else {
			struct drm_dsc_picture_parameter_set pps;

			drm_dsc_pps_payload_pack(&pps, &ctx->dsc);
			ret2 = mipi_dsi_picture_parameter_set(ctx->dsi, &pps);
			if (ret2 < 0)
				dev_err(&ctx->dsi->dev, "PPS failed: %d\\n", ret2);
			dev_info(&ctx->dsi->dev, "thor-pps: 使用生成的 PPS\\n");
		}

		if (pnp && of_property_read_bool(pnp, "thor,no-comp-mode")) {
			dev_info(&ctx->dsi->dev, "thor-pps: 跳过 compression mode\\n");
		} else {
			ret2 = mipi_dsi_compression_mode_ext(ctx->dsi, true,
							     MIPI_DSI_COMPRESSION_DSC, 0);
			if (ret2 < 0)
				dev_err(&ctx->dsi->dev, "compression mode failed: %d\\n", ret2);
			dev_info(&ctx->dsi->dev, "thor-pps: 已发 compression mode\\n");
		}
	}
'''
assert old in s, 'PPS block anchor'
s = s.replace(old, new, 1)
open(P, 'w', encoding='utf-8').write(s)
print('panel 驱动: 加了 vendor-pps / no-comp-mode 开关')
