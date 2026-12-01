#!/usr/bin/env python3
# revert_for_v9.py: 把内核恢复成 dsp3 那套"能推帧"的通道配置，只保留正确的 DSC 几何
# 1) 撤掉 1:1:1 DSC 拓扑补丁（回到主线原来的 2:2:1）
# 2) 撤掉 dpu cmd encoder 里的"每帧触发 TRIG_DMA"调用
# 3) 面板驱动改回 cmd mode + bpc=8（几何保持 720x25，PPS 用自己生成的）
K = '/mnt/f/thor/work/kernels/linux-6.14'

# ---------- 1. dpu_encoder.c 撤拓扑补丁 ----------
P = K + '/drivers/gpu/drm/msm/disp/dpu1/dpu_encoder.c'
s = open(P, encoding='utf-8').read()

s = s.replace('''	/*
	 * thor 本地补丁（来自 SoMainline/linux 2f53399a93b7 "drm/msm/dpu:
	 * Hack in 1:1:1 DSC topology"）：单 DSI + 2 slice/line 的面板需要 1:1:1，
	 * 主线原来写死 2:2:1。
	 */
	if (dpu_enc->dsc)
		num_dsc = 1;''', '''	/* See dpu_encoder_get_topology, we only support 2:2:1 topology */
	if (dpu_enc->dsc)
		num_dsc = 2;''')

s = s.replace('''		topology.num_dsc = 1;
		topology.num_lm = 1;
		topology.num_intf = 1;''', '''		topology.num_dsc = 2;
		topology.num_lm = 2;
		topology.num_intf = 1;''')

old_prep = '''	/* thor 本地补丁：不再假定 2LM/2DSC，按实际拿到的 hw_dsc 数量算（1:1:1）*/'''
new_prep = '''	/* coding only for 2LM, 2enc, 1 dsc config */'''
s = s.replace(old_prep, new_prep)

# prep_dsc 里恢复 2 的除数与循环
s = s.replace('''	int i;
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
	}''', '''	int i;

	for (i = 0; i < MAX_CHANNELS_PER_ENC; i++) {
		hw_pp[i] = dpu_enc->hw_pp[i];
		hw_dsc[i] = dpu_enc->hw_dsc[i];

		if (!hw_pp[i] || !hw_dsc[i]) {
			DPU_ERROR_ENC(dpu_enc, "invalid params for DSC\\n");
			return;
		}
	}''')
s = s.replace('''	if (num_dsc > 1)
		dsc_common_mode |= DSC_MODE_SPLIT_PANEL;''', '''	dsc_common_mode = DSC_MODE_SPLIT_PANEL;''')
s = s.replace('''	enc_ip_w = intf_ip_w / num_dsc;''', '''	enc_ip_w = intf_ip_w / 2;''')
s = s.replace('''	for (i = 0; i < num_dsc; i++)''', '''	for (i = 0; i < MAX_CHANNELS_PER_ENC; i++)''')
open(P, 'w', encoding='utf-8').write(s)
print('dpu_encoder.c: 拓扑补丁已撤')

# ---------- 2. dpu_encoder_phys_cmd.c 撤每帧触发 ----------
P2 = K + '/drivers/gpu/drm/msm/disp/dpu1/dpu_encoder_phys_cmd.c'
s2 = open(P2, encoding='utf-8').read()
import re as _re
m = _re.search(r'static void dpu_encoder_phys_cmd_trigger_start\(\n\t\tstruct dpu_encoder_phys \*phys_enc\)\n\{.*?\n\}\n', s2, _re.S)
assert m, 'trigger_start not found'
s2 = s2[:m.start()] + 'static void dpu_encoder_phys_cmd_trigger_start(\n\t\tstruct dpu_encoder_phys *phys_enc)\n{\n\tdpu_encoder_helper_trigger_start(phys_enc);\n}\n' + s2[m.end():]
open(P2, 'w', encoding='utf-8').write(s2)
print('dpu_encoder_phys_cmd.c: 每帧触发已撤')

# ---------- 3. 面板驱动：cmd mode + bpc8 ----------
P3 = K + '/drivers/gpu/drm/panel/panel-xiaomi-l138-0c-0a.c'
s3 = open(P3, encoding='utf-8').read()
s3 = s3.replace('dsi->mode_flags = MIPI_DSI_MODE_VIDEO | MIPI_DSI_MODE_VIDEO_BURST | MIPI_DSI_MODE_LPM;',
                'dsi->mode_flags = MIPI_DSI_MODE_LPM;')
s3 = s3.replace('ctx->dsc.bits_per_component = 10;', 'ctx->dsc.bits_per_component = 8;')
open(P3, 'w', encoding='utf-8').write(s3)
print('panel -0c-0a: cmd mode + bpc8')

# Makefile: 只编 -0c-0a
mk = K + '/drivers/gpu/drm/panel/Makefile'
t = open(mk, encoding='utf-8').read()
t = t.replace('obj-$(CONFIG_DRM_PANEL_XIAOMI_L138) += panel-xiaomi-l138-v3.o', '')
open(mk, 'w', encoding='utf-8').write(t)
print('Makefile: 只编 -0c-0a')
