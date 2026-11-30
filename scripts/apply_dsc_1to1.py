#!/usr/bin/env python3
# apply_dsc_1to1.py: 应用 Marijn Suijten 的 "Hack in 1:1:1 DSC topology"
# (SoMainline/linux commit 2f53399a93b79fe2e7d2c600038219ceb1410ce6) 到本地 6.14 树。
# 说明：主线 DPU 把 DSC 写死成 2LM/2DSC/1intf；但像 thor 这种"单 DSI + 2 slice/line"的
# 面板，正确的拓扑是 1:1:1（1 个 layer mixer、1 个 DSC、1 个接口）。
import re, sys

P = '/mnt/f/thor/work/kernels/linux-6.14/drivers/gpu/drm/msm/disp/dpu1/dpu_encoder.c'
s = open(P, encoding='utf-8').read()
orig = s

# 1) use_dsc_merge: num_dsc 2 -> 1
old = '''	/* See dpu_encoder_get_topology, we only support 2:2:1 topology */
	if (dpu_enc->dsc)
		num_dsc = 2;
'''
new = '''	/*
	 * thor 本地补丁（来自 SoMainline/linux 2f53399a93b7 "drm/msm/dpu:
	 * Hack in 1:1:1 DSC topology"）：单 DSI + 2 slice/line 的面板需要 1:1:1，
	 * 主线原来写死 2:2:1。
	 */
	if (dpu_enc->dsc)
		num_dsc = 1;
'''
assert old in s, 'use_dsc_merge 没找到'
s = s.replace(old, new, 1)

# 2) get_topology: num_dsc/num_lm 2 -> 1
old = '''		topology.num_dsc = 2;
		topology.num_lm = 2;
		topology.num_intf = 1;
'''
new = '''		topology.num_dsc = 1;
		topology.num_lm = 1;
		topology.num_intf = 1;
'''
assert old in s, 'get_topology 没找到'
s = s.replace(old, new, 1)

# 3) prep_dsc 重写
old_func = '''static void dpu_encoder_prep_dsc(struct dpu_encoder_virt *dpu_enc,
				 struct drm_dsc_config *dsc)
{
	/* coding only for 2LM, 2enc, 1 dsc config */
	struct dpu_encoder_phys *enc_master = dpu_enc->cur_master;
	struct dpu_hw_ctl *ctl = enc_master->hw_ctl;
	struct dpu_hw_dsc *hw_dsc[MAX_CHANNELS_PER_ENC];
	struct dpu_hw_pingpong *hw_pp[MAX_CHANNELS_PER_ENC];
	int this_frame_slices;
	int intf_ip_w, enc_ip_w;
	int dsc_common_mode;
	int pic_width;
	u32 initial_lines;
	int i;

	for (i = 0; i < MAX_CHANNELS_PER_ENC; i++) {
		hw_pp[i] = dpu_enc->hw_pp[i];
		hw_dsc[i] = dpu_enc->hw_dsc[i];

		if (!hw_pp[i] || !hw_dsc[i]) {
			DPU_ERROR_ENC(dpu_enc, "invalid params for DSC\\n");
			return;
		}
	}

	dsc_common_mode = 0;
	pic_width = dsc->pic_width;

	dsc_common_mode = DSC_MODE_SPLIT_PANEL;
	if (dpu_encoder_use_dsc_merge(enc_master->parent))
		dsc_common_mode |= DSC_MODE_MULTIPLEX;
	if (enc_master->intf_mode == INTF_MODE_VIDEO)
		dsc_common_mode |= DSC_MODE_VIDEO;

	this_frame_slices = pic_width / dsc->slice_width;
	intf_ip_w = this_frame_slices * dsc->slice_width;

	/*
	 * dsc merge case: when using 2 encoders for the same stream,
	 * no. of slices need to be same on both the encoders.
	 */
	enc_ip_w = intf_ip_w / 2;
	initial_lines = dpu_encoder_dsc_initial_line_calc(dsc, enc_ip_w);

	for (i = 0; i < MAX_CHANNELS_PER_ENC; i++)
		dpu_encoder_dsc_pipe_cfg(ctl, hw_dsc[i], hw_pp[i],
					 dsc, dsc_common_mode, initial_lines);
}'''

new_func = '''static void dpu_encoder_prep_dsc(struct dpu_encoder_virt *dpu_enc,
				 struct drm_dsc_config *dsc)
{
	/* thor 本地补丁：不再假定 2LM/2DSC，按实际拿到的 hw_dsc 数量算（1:1:1）*/
	struct dpu_encoder_phys *enc_master = dpu_enc->cur_master;
	struct dpu_hw_ctl *ctl = enc_master->hw_ctl;
	struct dpu_hw_dsc *hw_dsc[MAX_CHANNELS_PER_ENC];
	struct dpu_hw_pingpong *hw_pp[MAX_CHANNELS_PER_ENC];
	int this_frame_slices;
	int intf_ip_w, enc_ip_w;
	int dsc_common_mode;
	int pic_width;
	u32 initial_lines;
	int i;
	int num_dsc = 0;

	for (i = 0; i < MAX_CHANNELS_PER_ENC; i++) {
		hw_pp[i] = dpu_enc->hw_pp[i];
		hw_dsc[i] = dpu_enc->hw_dsc[i];

		if (!hw_pp[i] || !hw_dsc[i])
			break;
		num_dsc++;
	}

	if (!num_dsc) {
		DPU_ERROR_ENC(dpu_enc, "invalid params for DSC\\n");
		return;
	}

	dsc_common_mode = 0;
	pic_width = dsc->pic_width;

	if (num_dsc > 1)
		dsc_common_mode |= DSC_MODE_SPLIT_PANEL;
	if (dpu_encoder_use_dsc_merge(enc_master->parent))
		dsc_common_mode |= DSC_MODE_MULTIPLEX;
	if (enc_master->intf_mode == INTF_MODE_VIDEO)
		dsc_common_mode |= DSC_MODE_VIDEO;

	this_frame_slices = pic_width / dsc->slice_width;
	intf_ip_w = this_frame_slices * dsc->slice_width;

	enc_ip_w = intf_ip_w / num_dsc;
	initial_lines = dpu_encoder_dsc_initial_line_calc(dsc, enc_ip_w);

	for (i = 0; i < num_dsc; i++)
		dpu_encoder_dsc_pipe_cfg(ctl, hw_dsc[i], hw_pp[i],
					 dsc, dsc_common_mode, initial_lines);
}'''

assert old_func in s, 'prep_dsc 没找到'
s = s.replace(old_func, new_func, 1)

open(P, 'w', encoding='utf-8').write(s)
print('OK: 三处都改好了（%d -> %d 字节）' % (len(orig), len(s)))