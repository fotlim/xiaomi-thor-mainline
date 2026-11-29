#!/usr/bin/env python3
# dtbo_scan.py: 扫 Android dtbo 分区（dt_table 格式）里的每个 overlay，
# 找出含面板节点的那几个，导出成 .dtb/.dts 便于后续查看。
import struct, os, subprocess, sys

IMG = '/mnt/f/thor/work/dts-mainline/ref/dtbo_a.img'
OUTDIR = '/mnt/f/thor/work/dts-mainline/ref/dtbo_entries'
KEY = b'l1_38_0c_0a'
KEY2 = b'mdss-dsi-panel-name'

data = open(IMG, 'rb').read()
magic, total, hdr_size, ent_size, ent_count, ent_off, page_size, version = struct.unpack('>8I', data[:32])
print('magic=%08x total=%d hdr=%d ent_size=%d count=%d ent_off=%d page=%d ver=%d' %
      (magic, total, hdr_size, ent_size, ent_count, ent_off, page_size, version))
assert magic == 0xd7b7ab1e, '不是 dt_table'

os.makedirs(OUTDIR, exist_ok=True)

def dtb_strings(blob):
    # 简单抽出 FDT 字符串块里的所有字符串（够用来找关键字）
    if len(blob) < 40 or struct.unpack('>I', blob[:4])[0] != 0xd00dfeed:
        return b''
    try:
        off_struct, off_strings, off_rsvmap, off_struct_end, off_strings_end = struct.unpack('>5I', blob[8:28])
        return blob[off_strings:off_strings_end]
    except Exception:
        return b''

hits = []
for i in range(ent_count):
    e = ent_off + i * ent_size
    dt_size, dt_off, dt_id, dt_rev = struct.unpack('>4I', data[e:e + 16])
    blob = data[dt_off:dt_off + dt_size]
    st = dtb_strings(blob)
    if KEY in st:
        hits.append((i, dt_size, dt_off, 'l1_38'))
        print('entry %2d  size=%d  off=0x%x  含 l1_38_0c_0a' % (i, dt_size, dt_off))
    elif b'panel' in st and KEY2 in st:
        hits.append((i, dt_size, dt_off, 'panel'))
        print('entry %2d  size=%d  off=0x%x  含 mdss-dsi-panel-name' % (i, dt_size, dt_off))

print('\n总命中 %d 个' % len(hits))
for i, size, off, tag in hits:
    fn = os.path.join(OUTDIR, 'entry%02d_%s.dtb' % (i, tag))
    open(fn, 'wb').write(data[off:off + size])
    dts = fn.replace('.dtb', '.dts')
    r = subprocess.run(['dtc', '-I', 'dtb', '-O', 'dts', '-o', dts, fn],
                       capture_output=True)
    print('  -> %s (%s)' % (fn, 'ok' if r.returncode == 0 else 'dtc 失败'))