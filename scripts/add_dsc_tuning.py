#!/usr/bin/env python3
# add_dsc_tuning.py: 让 DSC 几何/bpc 可以从 DT 里改（免重编内核），并加一批调试打印
import re
K = '/mnt/f/thor/work/kernels/linux-6.14'

# ---------------- 1. 面板驱动：DT 可调 ----------------
P = K + '/drivers/gpu/drm/panel/panel-xiaomi-l138-0c-0a.c'
s = open(P, encoding='utf-8').read()

old = '''	ctx->dsc.slice_height = 25;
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
'''
new = '''	ctx->dsc.slice_height = 25;
	ctx->dsc.slice_width = 720;
	ctx->dsc.slice_count = 2;
	ctx->dsc.line_buf_depth = 11;
	ctx->dsc.bits_per_component = 8;
	ctx->dsc.bits_per_pixel = 8 << 4;
	ctx->dsc.block_pred_enable = true;
	ctx->dsc.pic_width = 1440;
	ctx->dsc.pic_height = 3200;
	ctx->dsc.convert_rgb = true;

	/*
	 * thor 调试补丁：允许从 DT 覆盖 DSC 关键参数，这样换几何只改 DTB 就行（1 分钟），
	 * 不用重编内核（40 分钟）。属性名见下面的 thor,*。
	 */
	{
		struct device_node *np = dsi->dev.of_node;
		u32 v;

		if (np) {
			if (!of_property_read_u32(np, "thor,slice-width", &v))
				ctx->dsc.slice_width = v;
			if (!of_property_read_u32(np, "thor,slice-height", &v))
				ctx->dsc.slice_height = v;
			if (!of_property_read_u32(np, "thor,slice-count", &v))
				ctx->dsc.slice_count = v;
			if (!of_property_read_u32(np, "thor,bpc", &v))
				ctx->dsc.bits_per_component = v;
			if (!of_property_read_u32(np, "thor,bpp-x16", &v))
				ctx->dsc.bits_per_pixel = v;
			if (!of_property_read_u32(np, "thor,line-buf-depth", &v))
				ctx->dsc.line_buf_depth = v;
		}
	}

	dev_info(&dsi->dev,
		 "thor-dsc-cfg: slice=%ux%u count=%u bpc=%u bpp=%u lbd=%u pic=%ux%u\\n",
		 ctx->dsc.slice_width, ctx->dsc.slice_height, ctx->dsc.slice_count,
		 ctx->dsc.bits_per_component, ctx->dsc.bits_per_pixel,
		 ctx->dsc.line_buf_depth, ctx->dsc.pic_width, ctx->dsc.pic_height);

	dsi->dsc = &ctx->dsc;
'''
assert old in s, 'panel dsc block not found'
s = s.replace(old, new, 1)
open(P, 'w', encoding='utf-8').write(s)
print('panel: DT 可调参数 + 打印')

# ---------------- 2. dsi_populate_dsc_params：打印最终参数 ----------------
P2 = K + '/drivers/gpu/drm/msm/dsi/dsi_host.c'
s2 = open(P2, encoding='utf-8').read()
old2 = '''	dsc->initial_scale_value = drm_dsc_initial_scale_value(dsc);
	dsc->line_buf_depth = dsc->bits_per_component + 1;

	return drm_dsc_compute_rc_parameters(dsc);
}'''
new2 = '''	dsc->initial_scale_value = drm_dsc_initial_scale_value(dsc);
	dsc->line_buf_depth = dsc->bits_per_component + 1;

	ret = drm_dsc_compute_rc_parameters(dsc);
	pr_info("thor-dsc-final: slice=%ux%u chunk=%u bpc=%u bpp=%u lbd=%u xmit=%u dec=%u scale_init=%u incr=%u decr=%u flbpg=%u nflbpg=%u slbpg=%u init_off=%u final_off=%u rc_model=%u ret=%d\\n",
		dsc->slice_width, dsc->slice_height, dsc->slice_chunk_size,
		dsc->bits_per_component, dsc->bits_per_pixel, dsc->line_buf_depth,
		dsc->initial_xmit_delay, dsc->initial_dec_delay, dsc->initial_scale_value,
		dsc->scale_increment_interval, dsc->scale_decrement_interval,
		dsc->first_line_bpg_offset, dsc->nfl_bpg_offset, dsc->slice_bpg_offset,
		dsc->initial_offset, dsc->final_offset, dsc->rc_model_size, ret);
	return ret;
}'''
assert old2 in s2, 'populate tail not found'
s2 = s2.replace(old2, new2, 1)

# dsi_update_dsc_timing 打印
old3 = '''	pkt_per_line = slice_per_intf;
'''
new3 = '''	pkt_per_line = slice_per_intf;

	pr_info("thor-dsc-timing: cmd=%d hdisplay=%u slice_per_intf=%u total_bytes=%u bytes_per_pkt=%u eol=%u pkt_per_line=%u\\n",
		is_cmd_mode, hdisplay, slice_per_intf, total_bytes_per_intf,
		bytes_per_pkt, eol_byte_num, pkt_per_line);
'''
assert old3 in s2, 'pkt_per_line not found'
s2 = s2.replace(old3, new3, 1)
open(P2, 'w', encoding='utf-8').write(s2)
print('dsi_host: 打印 dsc 最终参数 + dsc timing')

# ---------------- 3. dpu_encoder_prep_dsc：打印 num_dsc / enc_ip_w ----------------
P3 = K + '/drivers/gpu/drm/msm/disp/dpu1/dpu_encoder.c'
s3 = open(P3, encoding='utf-8').read()
old4 = '''	enc_ip_w = intf_ip_w / 2;
	initial_lines = dpu_encoder_dsc_initial_line_calc(dsc, enc_ip_w);
'''
new4 = '''	enc_ip_w = intf_ip_w / 2;
	initial_lines = dpu_encoder_dsc_initial_line_calc(dsc, enc_ip_w);

	pr_info("thor-dpu-dsc: slices_this_frame=%d intf_ip_w=%d enc_ip_w=%d initial_lines=%u mode=0x%x slice=%ux%u\\n",
		this_frame_slices, intf_ip_w, enc_ip_w, initial_lines,
		dsc_common_mode, dsc->slice_width, dsc->slice_height);
'''
assert old4 in s3, 'dpu prep_dsc tail not found'
s3 = s3.replace(old4, new4, 1)
open(P3, 'w', encoding='utf-8').write(s3)
print('dpu_encoder: 打印 dsc 拓扑参数')

# ---------------- 4. 面板驱动需要 of.h ----------------
P4 = K + '/drivers/gpu/drm/panel/panel-xiaomi-l138-0c-0a.c'
s4 = open(P4, encoding='utf-8').read()
if '#include <linux/of.h>' not in s4:
    m = list(re.finditer(r'^#include .*$', s4, re.M))
    pos = m[-1].end()
    s4 = s4[:pos] + '\n#include <linux/of.h>' + s4[pos:]
    open(P4, 'w', encoding='utf-8').write(s4)
    print('panel: 加 #include <linux/of.h>')
else:
    print('panel: of.h 已有')
