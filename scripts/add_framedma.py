#!/usr/bin/env python3
# add_framedma.py: 每帧把扫描输出帧的 IOVA/长度写给 DSI（cmd-mode 的 command-DMA 取数）
#   依据：vendor dsi_ctrl_hw_kickoff_non_embedded_mode 每帧写：
#     [base+0x48] = dma_base;  [base+0x4c] = dma_len(24bit);  [base+0x90] = 1 (trigger)
#   主线从不给"帧"设置 DMA 地址 -> FROM_FRAME_BUFFER 模式没有数据源。
#   DT 开关：thor,framedma；thor,framedma-shift（0 或 4，默认 0）
K = '/mnt/f/thor/work/kernels/linux-6.14'

# ---------- 1. msm_drv.h 声明 ----------
P1 = K + '/drivers/gpu/drm/msm/msm_drv.h'
s = open(P1, encoding='utf-8').read()
if 'msm_framebuffer_iova' not in s:
    anchor = 'struct drm_framebuffer *msm_framebuffer_create'
    assert anchor in s, 'msm_drv.h anchor'
    s = s.replace(anchor, 'u64 msm_framebuffer_iova(struct drm_framebuffer *fb);\n\n' + anchor, 1)
    open(P1, 'w', encoding='utf-8').write(s)
    print('msm_drv.h: 声明 msm_framebuffer_iova')
else:
    print('msm_drv.h: 已有')

# ---------- 2. msm_fb.c 实现 ----------
P2 = K + '/drivers/gpu/drm/msm/msm_fb.c'
s = open(P2, encoding='utf-8').read()
if 'u64 msm_framebuffer_iova' not in s:
    s = s.rstrip('\n') + '''

/* thor 本地补丁：给 DSI 拿扫描输出帧的 IOVA（cmd-mode command-DMA 用）*/
u64 msm_framebuffer_iova(struct drm_framebuffer *fb)
{
	struct msm_framebuffer *msm_fb;

	if (!fb)
		return 0;
	msm_fb = to_msm_framebuffer(fb);
	return msm_fb->iova[0];
}
EXPORT_SYMBOL(msm_framebuffer_iova);
'''
    open(P2, 'w', encoding='utf-8').write(s)
    print('msm_fb.c: 实现 msm_framebuffer_iova')
else:
    print('msm_fb.c: 已有')

# ---------- 3. dsi.h 声明 ----------
P3 = K + '/drivers/gpu/drm/msm/dsi/dsi.h'
s = open(P3, encoding='utf-8').read()
if 'msm_dsi_host_set_frame_dma' not in s:
    anchor = 'void msm_dsi_host_trigger_cmd_frame(struct mipi_dsi_host *host);'
    assert anchor in s
    s = s.replace(anchor, anchor + '\n/* thor: cmd-mode 每帧设置帧 DMA 地址/长度 */\nvoid msm_dsi_host_set_frame_dma(struct mipi_dsi_host *host, u64 paddr, u32 len);', 1)
    open(P3, 'w', encoding='utf-8').write(s)
    print('dsi.h: 声明 set_frame_dma')
else:
    print('dsi.h: 已有')

# ---------- 4. dsi_host.c 实现 ----------
P4 = K + '/drivers/gpu/drm/msm/dsi/dsi_host.c'
s = open(P4, encoding='utf-8').read()
if 'msm_dsi_host_set_frame_dma' not in s:
    anchor = 'void msm_dsi_host_trigger_cmd_frame(struct mipi_dsi_host *host)'
    assert anchor in s
    func = '''/*
 * thor 本地补丁：cmd-mode 下每帧告诉 DSI "这一帧的压缩数据在哪、多长"。
 * vendor 的 dsi_ctrl_hw_kickoff_non_embedded_mode 每帧写 base/len 后触发。
 */
static int thor_framedma_shift;		/* DT: thor,framedma-shift */
static bool thor_framedma_en;		/* DT: thor,framedma */

void msm_dsi_host_set_frame_dma(struct mipi_dsi_host *host, u64 paddr, u32 len)
{
	struct msm_dsi_host *msm_host = to_msm_dsi_host(host);
	u32 base_off = 0x44 + thor_framedma_shift;
	u32 len_off = 0x48 + thor_framedma_shift;

	if (!msm_host || !msm_host->power_on)
		return;

	dsi_write(msm_host, base_off, lower_32_bits(paddr));
	dsi_write(msm_host, len_off, len & 0xffffff);
	wmb();
}
EXPORT_SYMBOL(msm_dsi_host_set_frame_dma);

'''
    s = s.replace(anchor, func + anchor, 1)
    open(P4, 'w', encoding='utf-8').write(s)
    print('dsi_host.c: 实现 set_frame_dma')
else:
    print('dsi_host.c: 已有')

# ---------- 5. dsi_host.c parse_dt 读开关 ----------
s = open(P4, encoding='utf-8').read()
if 'thor,framedma-shift' not in s:
    anchor = '''		if (of_property_read_bool(dev->of_node, "thor,test-pattern")) {'''
    assert anchor in s
    add = '''		if (of_property_read_bool(dev->of_node, "thor,framedma")) {
			u32 sv = 0;

			thor_framedma_en = true;
			of_property_read_u32(dev->of_node, "thor,framedma-shift", &sv);
			thor_framedma_shift = (int)sv;
			pr_info("thor-framedma: enabled, shift=%d\\n", thor_framedma_shift);
		}
'''
    s = s.replace(anchor, add + anchor, 1)
    open(P4, 'w', encoding='utf-8').write(s)
    print('dsi_host.c: parse_dt 读 framedma 开关')
else:
    print('dsi_host.c: 开关已有')

# ---------- 6. dpu_encoder_phys_cmd.c 每帧调用 ----------
P6 = K + '/drivers/gpu/drm/msm/disp/dpu1/dpu_encoder_phys_cmd.c'
s = open(P6, encoding='utf-8').read()
if 'msm_dsi_host_set_frame_dma' not in s:
    anchor = '			msm_dsi_host_trigger_cmd_frame(priv->dsi[i]->host);'
    assert anchor in s
    add = '''			if (phys_enc->parent && phys_enc->parent->crtc) {
				struct drm_crtc_state *cs = phys_enc->parent->crtc->state;

				if (cs && cs->fb) {
					u32 flen = cs->fb->height * cs->fb->pitches[0];

					msm_dsi_host_set_frame_dma(priv->dsi[i]->host,
								   msm_framebuffer_iova(cs->fb), flen);
				}
			}
'''
    s = s.replace(anchor, add + anchor, 1)
    open(P6, 'w', encoding='utf-8').write(s)
    print('dpu_encoder_phys_cmd.c: 每帧设置帧 DMA')
else:
    print('dpu_encoder_phys_cmd.c: 已有')
