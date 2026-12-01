#!/usr/bin/env python3
# decode_vendor_pps.py: 把 vendor 的 PPS（init 数组第一包）逐字段解出来，
# 对照 DSC 规范，看看除了 bpc 之外还有哪些字段和主线自己算的不一样。
import re

H = '/mnt/f/thor/work/dts-mainline/out/panel-xiaomi-l138-cmds.h'
txt = open(H, encoding='utf-8').read()

# 找第一个数组里的前 136 个字节（7 字节头 + 129 字节 payload）
m = re.search(r'l138_on_cmd\[\]\s*=\s*\{(.*?)\};', txt, re.S)
assert m, 'array not found'
vals = [int(x, 16) for x in re.findall(r'0x([0-9a-fA-F]{2})', m.group(1))]
print('前 8 字节:', ' '.join('%02x' % v for v in vals[:8]))

hdr = vals[0:7]
print('header: type=0x%02x last=%d vc=%d ack=%d wait=%d dcs=0x%02x len=%d' %
      (hdr[0], hdr[1], hdr[2], hdr[3], hdr[4], hdr[5], hdr[6]))
pps = vals[8:8 + 128]
assert len(pps) == 128, len(pps)

def be(i):
    return (pps[i] << 8) | pps[i + 1]

print()
print('=== vendor PPS 字段解码 ===')
print('pps[0]  dsc_version       = 0x%02x  (major=%d minor=%d)' % (pps[0], pps[0] >> 4, pps[0] & 0xf))
print('pps[1]  pps_identifier    = %d' % pps[1])
print('pps[2]  reserved          = 0x%02x' % pps[2])
print('pps[3]  line_buf_depth|bpc= 0x%02x  (line_buf_depth=%d, bits_per_component=%d)'
      % (pps[3], pps[3] & 0xf, pps[3] >> 4))
print('pps[4]  flags             = 0x%02x  (bpp_hi=%d vbr=%d simple422=%d convert_rgb=%d block_pred=%d)'
      % (pps[4], (pps[4] >> 0) & 0x3, (pps[4] >> 2) & 1, (pps[4] >> 3) & 1, (pps[4] >> 4) & 1, (pps[4] >> 5) & 1))
print('pps[5]  bits_per_pixel lo = 0x%02x  (=> bpp = %d.%d)' % (pps[5], pps[5] >> 4, pps[5] & 0xf))
print('pps[6-7]   pic_height     = %d' % be(6))
print('pps[8-9]   pic_width      = %d' % be(8))
print('pps[10-11] slice_height   = %d' % be(10))
print('pps[12-13] slice_width    = %d' % be(12))
print('pps[14-15] chunk_size     = %d' % be(14))
print('pps[16-17] initial_xmit_delay = %d' % (((pps[16] & 0x3) << 8) | pps[17]))
print('pps[18-19] initial_dec_delay  = %d' % be(18))
print('pps[20]    reserved        = 0x%02x' % pps[20])
print('pps[21]    initial_scale_value = %d' % pps[21])
print('pps[22-23] scale_increment_interval = %d' % be(22))
print('pps[24-25] scale_decrement_interval = %d' % (be(24) & 0xfff))
print('pps[26-27] first_line_bpg_offset = %d' % (be(26) & 0x1f))
print('pps[28-29] nfl_bpg_offset      = %d' % be(28))
print('pps[30-31] slice_bpg_offset    = %d' % be(30))
print('pps[32-33] initial_offset      = %d' % be(32))
print('pps[34-35] final_offset        = %d' % be(34))
print('pps[36]    flatness_min_qp     = %d' % (pps[36] & 0x1f))
print('pps[37]    flatness_max_qp     = %d' % (pps[37] & 0x1f))
print('pps[38-39] rc_model_size       = %d' % be(38))
print()
print('完整 128 字节:')
for i in range(0, 128, 16):
    print('  %3d: %s' % (i, ' '.join('%02x' % v for v in pps[i:i + 16])))
