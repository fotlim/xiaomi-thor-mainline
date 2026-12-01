#!/usr/bin/env python3
# mk_v6_v7.py: 基于 v3（cmd mode + DSC bpc10 + vendor PPS）派生两个变体：
#   v6 = video mode + DSC bpc10 + vendor PPS   （lane 已修正为 0123）
#   v7 = video mode + 不用 DSC（30Hz）          （lane 已修正，纯净视频通路测试）
K = '/mnt/f/thor/work/kernels/linux-6.14/drivers/gpu/drm/panel/'
base = open(K + 'panel-xiaomi-l138-v3.c', encoding='utf-8').read()

# ---------------- v6 ----------------
s = base
s = s.replace('"xiaomi,l1-38-0c-0a-v3"', '"xiaomi,l1-38-0c-0a-v6"')
s = s.replace('.name = "panel-xiaomi-l138-v3"', '.name = "panel-xiaomi-l138-v6"')
s = s.replace('L138V3', 'L138V6')
s = s.replace('dsi->mode_flags = MIPI_DSI_MODE_LPM;',
              'dsi->mode_flags = MIPI_DSI_MODE_VIDEO | MIPI_DSI_MODE_VIDEO_BURST | MIPI_DSI_MODE_LPM;')
open(K + 'panel-xiaomi-l138-v6.c', 'w', encoding='utf-8').write(s)
print('v6 写出（video + DSC bpc10 + vendor PPS）')

# ---------------- v7 ----------------
s = base
s = s.replace('"xiaomi,l1-38-0c-0a-v3"', '"xiaomi,l1-38-0c-0a-v7"')
s = s.replace('.name = "panel-xiaomi-l138-v3"', '.name = "panel-xiaomi-l138-v7"')
s = s.replace('L138V3', 'L138V7')
s = s.replace('dsi->mode_flags = MIPI_DSI_MODE_LPM;',
              'dsi->mode_flags = MIPI_DSI_MODE_VIDEO | MIPI_DSI_MODE_VIDEO_BURST | MIPI_DSI_MODE_LPM;')
s = s.replace('\tdsi->dsc = &ctx->dsc;\n', '\t/* v7: 不用 DSC */\n')
# 去掉"发 vendor PPS + compression mode"那段
start = s.find('/*\n\t * V3：直接发 vendor 原始的 PPS')
assert start > 0, 'v3 PPS block not found'
end = s.find('dev_err(&ctx->dsi->dev, "compression mode failed: %d\\n", ret);', start)
assert end > start
end = s.find('\n', end) + 1
s = s[:start] + '\t/* v7: 跳过 PPS 和 compression mode */\n' + s[end:]
# 30 Hz
s = s.replace('.clock = 296832,', '.clock = 160000,')
open(K + 'panel-xiaomi-l138-v7.c', 'w', encoding='utf-8').write(s)
print('v7 写出（video 无 DSC 30Hz）')

# ---------------- Makefile ----------------
mk = K + 'Makefile'
t = open(mk, encoding='utf-8').read()
t = t.replace('obj-$(CONFIG_DRM_PANEL_XIAOMI_L138) += panel-xiaomi-l138-v3.o',
              'obj-$(CONFIG_DRM_PANEL_XIAOMI_L138) += panel-xiaomi-l138-v6.o\nobj-$(CONFIG_DRM_PANEL_XIAOMI_L138) += panel-xiaomi-l138-v7.o')
open(mk, 'w', encoding='utf-8').write(t)
print('Makefile: 编 v6 + v7')
