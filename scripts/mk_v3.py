#!/usr/bin/env python3
# mk_v3.py: 生成 V3 变体 —— 完全按 vendor 的做法：
#   * cmd mode（面板原生）
#   * DSC bpc=10（对应 vendor 的 PPS）
#   * 直接发 vendor 原始 PPS（不自己生成）
#   * 几何 720x25 / 2 slice（来自 vendor PPS）
# 这是"最忠实复刻 vendor"的配置，用来验证 DSC 解码是否只是被 8bpc 弄坏了。
src = '/mnt/f/thor/work/kernels/linux-6.14/drivers/gpu/drm/panel/panel-xiaomi-l138-0c-0a.c'
dst = '/mnt/f/thor/work/kernels/linux-6.14/drivers/gpu/drm/panel/panel-xiaomi-l138-v3.c'
s = open(src, encoding='utf-8').read()

# 名字/兼容性
s = s.replace('"xiaomi,l1-38-0c-0a"', '"xiaomi,l1-38-0c-0a-v3"')
s = s.replace('L138', 'L138V3')
s = s.replace('.name = "panel-xiaomi-l138",', '.name = "panel-xiaomi-l138-v3",')

# bpc 10
s = s.replace('ctx->dsc.bits_per_component = 8;', 'ctx->dsc.bits_per_component = 10;')

# 发 vendor 原始 PPS（第一包 = 7 字节头 + 129 字节 payload），不再自己生成
old_block_start = s.find('\t{\n\t\tstruct drm_dsc_picture_parameter_set pps;')
assert old_block_start > 0
old_block_end = s.find('\n\t}\n', old_block_start)
assert old_block_end > old_block_start
new_block = '''	/*
	 * V3：直接发 vendor 原始的 PPS（第一包，0x9e + 128 字节），不做任何改写，
	 * 这样面板解码器看到的参数和 vendor 内核下发的完全一致。
	 */
	ret = l138_send_cmds(ctx, l138_on_cmd, 7 + 129);
	if (ret < 0)
		goto err;

	/* 告诉面板"接下来是 DSC 压缩流" */
	ret = mipi_dsi_compression_mode_ext(ctx->dsi, true, MIPI_DSI_COMPRESSION_DSC, 0);
	if (ret < 0)
		dev_err(&ctx->dsi->dev, "compression mode failed: %d\\n", ret);
'''
s = s[:old_block_start] + new_block + s[old_block_end + 3:]

# 后续 init 命令从第 136 字节开始（和原来一样 l138_on_cmd + 7 + 129）
assert 'l138_send_cmds(ctx, l138_on_cmd + 7 + 129' in s

# mode_flags：cmd mode（去掉 VIDEO）
s = s.replace('dsi->mode_flags = MIPI_DSI_MODE_VIDEO | MIPI_DSI_MODE_VIDEO_BURST | MIPI_DSI_MODE_LPM;',
              'dsi->mode_flags = MIPI_DSI_MODE_LPM;')

open(dst, 'w', encoding='utf-8').write(s)
print('写出', dst)

mk = '/mnt/f/thor/work/kernels/linux-6.14/drivers/gpu/drm/panel/Makefile'
t = open(mk, encoding='utf-8').read()
t = t.replace('# obj-$(CONFIG_DRM_PANEL_XIAOMI_L138) += panel-xiaomi-l138-0c-0a.o',
              'obj-$(CONFIG_DRM_PANEL_XIAOMI_L138) += panel-xiaomi-l138-0c-0a.o')
t = t.replace('obj-$(CONFIG_DRM_PANEL_XIAOMI_L138) += panel-xiaomi-l138-nodsc.o',
              '# obj-$(CONFIG_DRM_PANEL_XIAOMI_L138) += panel-xiaomi-l138-nodsc.o\nobj-$(CONFIG_DRM_PANEL_XIAOMI_L138) += panel-xiaomi-l138-v3.o')
open(mk, 'w', encoding='utf-8').write(t)
print('Makefile: 恢复 DSC 版，加 v3，去掉 nodsc')
