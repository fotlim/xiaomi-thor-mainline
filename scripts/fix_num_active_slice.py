#!/usr/bin/env python3
# fix_num_active_slice.py: 修正 num_active_slice_per_enc
#   主线 dpu_hw_dsc_config_1_2():
#       num_active_slice_per_enc = dsc->slice_count;
#       if (mode & DSC_MODE_MULTIPLEX) num_active_slice_per_enc = dsc->slice_count / 2;
#   vendor（反汇编 sde_hw_dsc_config.5290 @0xfce00):
#       bfi w2, slice_count, #7, #2   => DSC_CMN_MAIN_CNF 里直接写 slice_count
#       max_addr = 2400 / slice_count - 1
#   即：只有"2 个 DSC 各分担一半 slice"时才该 /2。单 DSC + MULTIPLEX 必须用 slice_count。
#
# 做法：prep_dsc 在 num_dsc > 1 时额外置一个私有标志位 BIT(4)（不会写进硬件，
#       DSC_CMN_MAIN_CNF 只用 BIT0/BIT1），dsc_config_1_2 依据它决定是否 /2。
K = '/mnt/f/thor/work/kernels/linux-6.14'

# ---- 1. prep_dsc: 单 DSC 时不留私有位；双 DSC 时置 BIT(4) ----
P1 = K + '/drivers/gpu/drm/msm/disp/dpu1/dpu_encoder.c'
s = open(P1, encoding='utf-8').read()
old1 = '''	if (dpu_encoder_use_dsc_merge(enc_master->parent) || dsc->slice_count > 1)
		dsc_common_mode |= DSC_MODE_MULTIPLEX;'''
new1 = '''	if (dpu_encoder_use_dsc_merge(enc_master->parent) || dsc->slice_count > 1)
		dsc_common_mode |= DSC_MODE_MULTIPLEX;
	/* thor: 双 DSC 分担 slice 时置私有位 BIT(4)，供 dsc_config_1_2 判断是否 /2 */
	if (num_dsc > 1)
		dsc_common_mode |= BIT(4);'''
assert old1 in s, 'prep anchor'
s = s.replace(old1, new1, 1)
open(P1, 'w', encoding='utf-8').write(s)
print('dpu_encoder.c: 双 DSC 时置 BIT(4)')

# ---- 2. dsc_config_1_2: 依 BIT(4) 决定是否 /2 ----
P2 = K + '/drivers/gpu/drm/msm/disp/dpu1/dpu_hw_dsc_1_2.c'
s = open(P2, encoding='utf-8').read()
old2 = '''	num_active_slice_per_enc = dsc->slice_count;
	if (mode & DSC_MODE_MULTIPLEX)
		num_active_slice_per_enc = dsc->slice_count / 2;'''
new2 = '''	num_active_slice_per_enc = dsc->slice_count;
	/*
	 * thor 本地补丁：只有"两个 DSC 分担同一行的 slice"（prep_dsc 置了 BIT(4)）
	 * 才把 active slice 数减半。单 DSC + MULTIPLEX 时必须保持 slice_count，
	 * 否则硬件只按 1 个 active slice 配置，面板收到的流结构不对（实测蓝屏）。
	 * vendor 反汇编（sde_hw_dsc_config.5290）里也是直接写 slice_count。
	 */
	if (mode & BIT(4))
		num_active_slice_per_enc = dsc->slice_count / 2;'''
assert old2 in s, 'dsc12 anchor'
s = s.replace(old2, new2, 1)
open(P2, 'w', encoding='utf-8').write(s)
print('dpu_hw_dsc_1_2.c: 依 BIT(4) 决定是否 /2')
