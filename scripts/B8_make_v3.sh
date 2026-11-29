#!/bin/bash
# V3: 我们的 DTB，但把 chosen/bootargs 改成带上 panic=10（关键！）
set -o pipefail
O=/mnt/f/thor/work/dts-mainline/out
S=/mnt/f/thor/work/dts-mainline/scripts

python3 "$S/dtb_variant.py" "$O/sm8475-xiaomi-thor.dtb" "$O/thor-v3-panic.dtb" \
  --set '/chosen/bootargs=console=tty0 loglevel=8 ignore_loglevel panic=10' || exit 1

echo "=== 回读 ==="
python3 - "$O/thor-v3-panic.dtb" <<'PY'
import sys, libfdt
fdt = libfdt.Fdt(bytearray(open(sys.argv[1],'rb').read()))
off = fdt.path_offset('/chosen')
print('  bootargs =', fdt.getprop(off, 'bootargs').as_str())
print('  size =', fdt.totalsize())
PY
dtc -I dtb -O dts "$O/thor-v3-panic.dtb" 2>/dev/null | sed -n '/chosen {/,/^\t};/p' | head -14