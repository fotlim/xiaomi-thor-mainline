#!/usr/bin/env python3
# add_pushcount.py: 统计 DSI 帧 DMA 完成次数 + dump 实际发出的 PPS 字节
K = '/mnt/f/thor/work/kernels/linux-6.14'

# ---------- dsi_host.c ----------
P = K + '/drivers/gpu/drm/msm/dsi/dsi_host.c'
s = open(P, encoding='utf-8').read()

# 1) CMD_DMA_DONE 计数
old = '''	if (isr & DSI_IRQ_CMD_DMA_DONE)
		complete(&msm_host->dma_comp);'''
new = '''	if (isr & DSI_IRQ_CMD_DMA_DONE) {
		static u32 thor_dma_done_cnt;

		thor_dma_done_cnt++;
		if (thor_dma_done_cnt <= 4 || (thor_dma_done_cnt % 200) == 0)
			pr_info("thor-push: cmd_dma_done=%u\\n", thor_dma_done_cnt);
		complete(&msm_host->dma_comp);
	}'''
assert old in s, 'dma_done anchor'
s = s.replace(old, new, 1)

# 2) ERROR 计数（不是只打一次）
old2 = '''		if (!thor_dumped) {
			thor_dumped = true;
			pr_info("thor-dsi-err: isr=%08x'''
new2 = '''		if (!thor_dumped) {
			thor_dumped = true;
			pr_info("thor-dsi-err: isr=%08x'''
assert old2 in s

# 3) dump PPS 字节（在 panel 驱动发 PPS 前，用 msm_host->dsc 生成同样的包）
old3 = '''	pr_info("thor-dsc-final: slice=%ux%u chunk=%u'''
new3 = '''	{
		struct drm_dsc_picture_parameter_set p;
		int k;

		drm_dsc_pps_payload_pack(&p, dsc);
		pr_info("thor-pps-bytes:");
		for (k = 0; k < (int)sizeof(p); k++)
			pr_cont(" %02x", ((u8 *)&p)[k]);
		pr_cont("\\n");
	}

	pr_info("thor-dsc-final: slice=%ux%u chunk=%u'''
assert old3 in s, 'dsc-final anchor'
s = s.replace(old3, new3, 1)

# 4) cmd 模式配置完后再打一次 CTRL / CMD_DMA_CTRL / MDP_STREAM0（驱动自己读，可靠）
old4 = '''		dsi_write(msm_host, REG_DSI_CMD_MDP_STREAM0_TOTAL,
			DSI_CMD_MDP_STREAM0_TOTAL_H_TOTAL(hdisplay) |
			DSI_CMD_MDP_STREAM0_TOTAL_V_TOTAL(mode->vdisplay));'''
new4 = '''		dsi_write(msm_host, REG_DSI_CMD_MDP_STREAM0_TOTAL,
			DSI_CMD_MDP_STREAM0_TOTAL_H_TOTAL(hdisplay) |
			DSI_CMD_MDP_STREAM0_TOTAL_V_TOTAL(mode->vdisplay));

		pr_info("thor-cmdcfg: CTRL=%08x DMA_CTRL=%08x S0_CTRL=%08x S0_TOTAL=%08x CCOMP=%08x CCOMP2=%08x\\n",
			dsi_read(msm_host, REG_DSI_CTRL),
			dsi_read(msm_host, REG_DSI_CMD_DMA_CTRL),
			dsi_read(msm_host, REG_DSI_CMD_MDP_STREAM0_CTRL),
			dsi_read(msm_host, REG_DSI_CMD_MDP_STREAM0_TOTAL),
			dsi_read(msm_host, REG_DSI_COMMAND_COMPRESSION_MODE_CTRL),
			dsi_read(msm_host, REG_DSI_COMMAND_COMPRESSION_MODE_CTRL2));'''
assert old4 in s, 'stream0 anchor'
s = s.replace(old4, new4, 1)
open(P, 'w', encoding='utf-8').write(s)
print('dsi_host.c: 加 push 计数 + PPS dump + cmdcfg dump')
