#!/usr/bin/env python3
# force_single_packet.py: cmd mode 下把整行合成 1 个 DCS packet（pkt_per_line=1）
# 依据：1440x25(pkt_per_line=1) 能出画面，720x25(pkt_per_line=2) 全黑
K = '/mnt/f/thor/work/kernels/linux-6.14'
P = K + '/drivers/gpu/drm/msm/dsi/dsi_host.c'
s = open(P, encoding='utf-8').read()

# 1) cmd 分支的 wc：整行一个 packet
old = '''		else
			/*
			 * When DSC is enabled, WC = slice_chunk_size * slice_per_pkt + 1.
			 * Currently, the driver only supports default value of slice_per_pkt = 1
			 *
			 * TODO: Expand mipi_dsi_device struct to hold slice_per_pkt info
			 *       and adjust DSC math to account for slice_per_pkt.
			 */
			wc = msm_host->dsc->slice_chunk_size + 1;'''
new = '''		else {
			/*
			 * thor 本地补丁：mainline 默认 WC = slice_chunk_size + 1，
			 * 也就是每个 slice 一个 packet（pkt_per_line = slice_per_intf）。
			 * 实测这块面板/这颗 DSI 在 pkt_per_line > 1 时推不出帧，
			 * 所以这里把整行合成一个 packet：WC = chunk * slice_per_intf + 1。
			 */
			u32 spi = DIV_ROUND_UP(mode->hdisplay, msm_host->dsc->slice_width);

			wc = msm_host->dsc->slice_chunk_size * spi + 1;
			pr_info("thor-onepkt: wc=%u (chunk=%u slice_per_intf=%u)\\n",
				wc, msm_host->dsc->slice_chunk_size, spi);
		}'''
assert old in s, 'wc anchor'
s = s.replace(old, new, 1)

# 2) dsi_update_dsc_timing：强制 pkt_per_line = 1，bytes_per_pkt = 整行
old2 = '''	pkt_per_line = slice_per_intf;
'''
new2 = '''	pkt_per_line = slice_per_intf;
	/* thor: 强制每行一个 packet（绕开 mainline cmd-mode 多 packet 路径） */
	pkt_per_line = 1;
	bytes_per_pkt = dsc->slice_chunk_size * slice_per_intf;
'''
assert old2 in s, 'pkt anchor'
s = s.replace(old2, new2, 1)

open(P, 'w', encoding='utf-8').write(s)
print('dsi_host.c: 已改成整行单 packet')
