#!/bin/bash
# dump_trig_tbl.sh: 读 .rodata+0x72948 处的 6 项触发源表
K=/mnt/f/thor/work/dts-mainline/ref/vendor_mods
cd "$K" || exit 1
RO_OFF=$(aarch64-linux-gnu-objdump -h msm_drm.ko | awk '/\.rodata /{print "0x"$6}')
echo ".rodata file offset = $RO_OFF"
python3 - "$RO_OFF" <<'PY'
import sys
base = int(sys.argv[1], 16)
off = base + 0x72948
with open('/mnt/f/thor/work/dts-mainline/ref/vendor_mods/msm_drm.ko','rb') as f:
    f.seek(off)
    b = f.read(32)
print('file offset = 0x%x' % off)
print('bytes:', ' '.join('%02x' % x for x in b[:16]))
print('前 6 项（触发源表）:', ' '.join('%02x' % x for x in b[:6]), '=>', list(b[:6]))
PY
