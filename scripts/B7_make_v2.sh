#!/bin/bash
# 生成 thor DTB 的变体：先看 /chosen 下有什么，再删掉 framebuffer
set -o pipefail
O=/mnt/f/thor/work/dts-mainline/out
S=/mnt/f/thor/work/dts-mainline/scripts
SRC="$O/sm8475-xiaomi-thor.dtb"

echo "=== /chosen 子节点 ==="
python3 - "$SRC" <<'PY'
import sys, libfdt
fdt = libfdt.Fdt(bytearray(open(sys.argv[1],'rb').read()))
off = fdt.path_offset('/chosen')
c = fdt.first_subnode(off)
while c and c > 0:
    print('  /chosen/' + fdt.get_name(c))
    c = fdt.next_subnode(c)
PY

echo
echo "=== 生成 V2：删掉 /chosen/framebuffer@b8000000 ==="
python3 "$S/dtb_variant.py" "$SRC" "$O/thor-v2-nofb.dtb" --drop /chosen/framebuffer@b8000000 || exit 1

echo
echo "=== 校验 V2 ==="
python3 - "$O/thor-v2-nofb.dtb" <<'PY'
import sys, libfdt
fdt = libfdt.Fdt(bytearray(open(sys.argv[1],'rb').read()))
print('  size =', fdt.totalsize())
off = fdt.path_offset('/chosen')
c = fdt.first_subnode(off)
n = 0
while c and c > 0:
    print('  /chosen/' + fdt.get_name(c)); n += 1
    c = fdt.next_subnode(c)
if n == 0:
    print('  /chosen 下已无子节点 OK')
b = fdt.getprop(off, 'bootargs').as_str()
print('  bootargs =', b)
m = fdt.path_offset('/memory')
reg = fdt.getprop(m, 'reg')
print('  /memory reg 字节数 =', len(bytes(reg)))
PY
echo
echo "=== 用 fdtdump 交叉确认（只看 /chosen 段）==="
dtc -I dtb -O dts "$O/thor-v2-nofb.dtb" 2>/dev/null | sed -n '/chosen {/,/};/p' | head -12