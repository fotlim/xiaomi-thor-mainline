#!/usr/bin/env python3
# apply_frame_trigger.py: 给主线打个"每帧触发 DSI 命令 DMA"的补丁
#
# 背景：cmd-mode 下帧的推送要靠 DSI 的 REG_DSI_TRIG_DMA=1 触发
# （和 msm_dsi_host_cmd_xfer_commit() 里发 DCS 命令时一样），
# 但主线从来没在"帧"这条路上写过它，DPU 的 INTF_DSI_CMD_MODE_TRIGGER_EN 也只是定义未用。
# 结果：第一帧之后 frame_done_cnt 恒为 0，后续 atomic commit 一直等上一帧完成而卡死。
#
# 这个补丁在 dpu cmd encoder 的 trigger_start 之后直接踢一下 DSI。
import re

K = '/mnt/f/thor/work/kernels/linux-6.14'

# ---- 1. dsi.h: 声明 ----
P1 = K + '/drivers/gpu/drm/msm/dsi/dsi.h'
s = open(P1, encoding='utf-8').read()
anchor = 'void msm_dsi_host_cmd_xfer_commit(struct mipi_dsi_host *host,'
if anchor not in s:
    raise SystemExit('dsi.h 里找不到 cmd_xfer_commit 声明')
add = anchor + '\n/* thor 本地补丁：cmd-mode 每帧触发 DSI 的命令 DMA */\nvoid msm_dsi_host_trigger_cmd_frame(struct mipi_dsi_host *host);'
if 'msm_dsi_host_trigger_cmd_frame' not in s:
    s = s.replace(anchor, add, 1)
    open(P1, 'w', encoding='utf-8').write(s)
    print('dsi.h: 加了声明')
else:
    print('dsi.h: 已存在')

# ---- 2. dsi_host.c: 实现 ----
P2 = K + '/drivers/gpu/drm/msm/dsi/dsi_host.c'
s = open(P2, encoding='utf-8').read()
func = '''
/* thor 本地补丁：cmd-mode 下每帧触发一次 DSI 命令 DMA（帧数据来自 framebuffer）*/
void msm_dsi_host_trigger_cmd_frame(struct mipi_dsi_host *host)
{
	struct msm_dsi_host *msm_host = to_msm_dsi_host(host);

	if (!msm_host || !msm_host->power_on)
		return;

	dsi_write(msm_host, REG_DSI_TRIG_DMA, 1);
	/* Make sure trigger happens */
	wmb();
}
EXPORT_SYMBOL(msm_dsi_host_trigger_cmd_frame);
'''
anchor = 'void msm_dsi_host_cmd_xfer_commit(struct mipi_dsi_host *host, u32 dma_base,'
if anchor not in s:
    raise SystemExit('dsi_host.c 里找不到 cmd_xfer_commit 定义')
if 'msm_dsi_host_trigger_cmd_frame' not in s:
    s = s.replace(anchor, func.lstrip('\n') + '\n' + anchor, 1)
    open(P2, 'w', encoding='utf-8').write(s)
    print('dsi_host.c: 加了实现')
else:
    print('dsi_host.c: 已存在')

# ---- 3. dpu_encoder_phys_cmd.c: 在 trigger_start 里调用 ----
P3 = K + '/drivers/gpu/drm/msm/disp/dpu1/dpu_encoder_phys_cmd.c'
s = open(P3, encoding='utf-8').read()
old = '''static void dpu_encoder_phys_cmd_trigger_start(
		struct dpu_encoder_phys *phys_enc)
{
	dpu_encoder_helper_trigger_start(phys_enc);
}
'''
new = '''static void dpu_encoder_phys_cmd_trigger_start(
		struct dpu_encoder_phys *phys_enc)
{
	dpu_encoder_helper_trigger_start(phys_enc);

	/*
	 * thor 本地补丁：cmd-mode 下帧要靠 DSI 的 REG_DSI_TRIG_DMA 触发，
	 * 主线从没写过 ⇒ frame_done 永远不来、commit 卡死。这里在 CTL start 之后
	 * 直接踢一下 DSI 的命令 DMA。
	 */
	if (phys_enc->dpu_kms && phys_enc->dpu_kms->dev) {
		struct msm_drm_private *priv = phys_enc->dpu_kms->dev->dev_private;
		int i;

		for (i = 0; i < ARRAY_SIZE(priv->dsi); i++) {
			if (!priv->dsi[i] || !priv->dsi[i]->host)
				continue;
			msm_dsi_host_trigger_cmd_frame(priv->dsi[i]->host);
			break;
		}
	}
}
'''
if old not in s:
    raise SystemExit('dpu_encoder_phys_cmd.c 里找不到 trigger_start')
if 'msm_dsi_host_trigger_cmd_frame' not in s:
    s = s.replace(old, new, 1)
    open(P3, 'w', encoding='utf-8').write(s)
    print('dpu_encoder_phys_cmd.c: 加了调用')
else:
    print('dpu_encoder_phys_cmd.c: 已存在')

# ---- 4. 确认 dpu_encoder_phys_cmd.c 有需要的 include ----
s = open(P3, encoding='utf-8').read()
if '#include "dsi.h"' not in s:
    # 在最后一个 include 之后插入
    m = list(re.finditer(r'^#include .*$', s, re.M))
    if m:
        pos = m[-1].end()
        s = s[:pos] + '\n#include "dsi.h"' + s[pos:]
        open(P3, 'w', encoding='utf-8').write(s)
        print('dpu_encoder_phys_cmd.c: 加了 #include "dsi.h"')
print('done')