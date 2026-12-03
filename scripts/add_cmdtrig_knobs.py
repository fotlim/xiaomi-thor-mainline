#!/usr/bin/env python3
# add_cmdtrig_knobs.py: 按 vendor msm_drm.ko 反汇编结论，补 DSI 的 cmd-DMA 寄存器
#  0x84 : 触发源 (bit[3:0])，bit16
#  0x90 : 触发（写 1）
#  0x100: word count（|0x10000000）
#  0x104: window (start | end<<16)
# 全部通过 DT 属性开关，方便扫参数（不用重编）：
#  thor,cmdtrig-src = <u32>   ; 有则写 0x84 = src | (1<<16)
#  thor,cmdtrig-wc  = <u32>   ; 1 = chunk*slice_per_intf+1, 2 = chunk+1, 其它 = 原值
#  thor,cmdtrig-fire = <1>    ; 有则额外写 0x90 = 1
K = '/mnt/f/thor/work/kernels/linux-6.14'
P = K + '/drivers/gpu/drm/msm/dsi/dsi_host.c'
s = open(P, encoding='utf-8').read()

anchor = '''		pr_info("thor-cmdcfg: CTRL=%08x DMA_CTRL=%08x S0_CTRL=%08x S0_TOTAL=%08x CCOMP=%08x CCOMP2=%08x\\n",'''
assert anchor in s, 'cmdcfg anchor'

block = '''		/* thor 本地补丁：按 vendor msm_drm.ko 反汇编补 cmd-DMA 寄存器（DT 开关） */
		if (msm_host->dsc) {
			struct device_node *tnp = msm_host->pdev->dev.of_node;
			u32 tv;

			if (tnp && !of_property_read_u32(tnp, "thor,cmdtrig-src", &tv)) {
				dsi_write(msm_host, 0x84, (tv & 0xf) | (1u << 16));
				pr_info("thor-cmdtrig: 0x84 <- %08x\\n", (tv & 0xf) | (1u << 16));
			}
			if (tnp && !of_property_read_u32(tnp, "thor,cmdtrig-wc", &tv)) {
				u32 spi = DIV_ROUND_UP(mode->hdisplay, msm_host->dsc->slice_width);
				u32 wcv;

				if (tv == 1)
					wcv = msm_host->dsc->slice_chunk_size * spi + 1;
				else if (tv == 2)
					wcv = msm_host->dsc->slice_chunk_size + 1;
				else
					wcv = tv;
				dsi_write(msm_host, 0x100, wcv | 0x10000000u);
				dsi_write(msm_host, 0x104, wcv << 16);
				pr_info("thor-cmdtrig: 0x100 <- %08x 0x104 <- %08x\\n",
					wcv | 0x10000000u, wcv << 16);
			}
			if (tnp && !of_property_read_u32(tnp, "thor,cmdtrig-fire", &tv)) {
				dsi_write(msm_host, 0x90, 1);
				pr_info("thor-cmdtrig: 0x90 <- 1\\n");
			}
		}

'''
s = s.replace(anchor, block + anchor, 1)
open(P, 'w', encoding='utf-8').write(s)
print('dsi_host.c: 已加 cmd-DMA 寄存器开关（0x84/0x90/0x100/0x104）')
