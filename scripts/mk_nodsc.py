#!/usr/bin/env python3
# mk_nodsc.py: 从生成的 panel 驱动做一个"不用 DSC 的 30Hz video 模式"测试变体
# 目的：隔离 DSC —— 如果不用 DSC 能正常显示，就说明问题在 DSC 编解码；
#       如果还是蓝屏，说明视频通路本身有问题。
# 带宽：1440x3200x24bpp@30Hz = 3.3 Gbps / 4 lane = 830 Mbps/lane，完全够。
src = '/mnt/f/thor/work/kernels/linux-6.14/drivers/gpu/drm/panel/panel-xiaomi-l138-0c-0a.c'
dst = '/mnt/f/thor/work/kernels/linux-6.14/drivers/gpu/drm/panel/panel-xiaomi-l138-nodsc.c'
s = open(src, encoding='utf-8').read()

# 1) 改 compatible / 名字，避免冲突
s = s.replace('"xiaomi,l1-38-0c-0a"', '"xiaomi,l1-38-0c-0a-nodsc"')
s = s.replace('L138', 'L138NODSC')

# 2) 去掉 DSC 绑定
s = s.replace('\tdsi->dsc = &ctx->dsc;\n', '\t/* NODSC 测试：不使用 DSC */\n')

# 3) 不发 PPS / compression mode：把 prepare 里 PPS 那段整块跳过
import re
start = s.find('\t{\n\t\tstruct drm_dsc_picture_parameter_set pps;')
assert start > 0, 'PPS block not found'
end = s.find('\n\t}\n', start)
assert end > start, 'PPS block end not found'
s = s[:start] + '\t/* NODSC 测试：跳过 PPS 与 compression mode */\n' + s[end + 3:]

# 4) 30 Hz：clock 减半（1440x3200@30 约 138.2 MHz，给点余量取 160 MHz）
s = re.sub(r'\.clock = 296832,', '.clock = 160000,', s)
s = re.sub(r'\.vrefresh = 60,', '.vrefresh = 30,', s)

open(dst, 'w', encoding='utf-8').write(s)
print('写出', dst)

# 5) Makefile 加一行
mk = '/mnt/f/thor/work/kernels/linux-6.14/drivers/gpu/drm/panel/Makefile'
t = open(mk, encoding='utf-8').read()
if 'panel-xiaomi-l138-nodsc.o' not in t:
    t = t.rstrip('\n') + '\nobj-$(CONFIG_DRM_PANEL_XIAOMI_L138) += panel-xiaomi-l138-nodsc.o\n'
    open(mk, 'w', encoding='utf-8').write(t)
    print('Makefile 加好')
