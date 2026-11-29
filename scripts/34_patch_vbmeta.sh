#!/bin/bash
# 把 vbmeta 的 flags 改成 3（关闭 hash-tree + 关闭 verification），供自定义 vendor_boot 放行
# 用法: 34_patch_vbmeta.sh <原厂 vbmeta.img> <输出 vbmeta-flags3.img>
set -o pipefail
SRC=${1:?用法: $0 <vbmeta.img> <out.img>}
OUT=${2:?用法: $0 <vbmeta.img> <out.img>}
S=/mnt/f/thor/work/dts-mainline/scripts

echo "=== 原厂 vbmeta 头 ==="
python3 "$S/vbmeta_inspect.py" "$SRC"

echo
echo "=== 打补丁：flags -> 3（offset 120，大端 u32）==="
python3 - "$SRC" "$OUT" <<'PY'
import struct, sys
src, out = sys.argv[1], sys.argv[2]
data = bytearray(open(src, "rb").read())
assert data[:4] == b"AVB0", "不是 vbmeta"
old = struct.unpack_from(">I", data, 120)[0]
struct.pack_into(">I", data, 120, old | 3)
open(out, "wb").write(data)
print("  flags: 0x%x -> 0x%x  (大小 %d -> %d)" % (old, old | 3, len(open(src,'rb').read()), len(data)))
PY

echo
echo "=== 补丁后回读 ==="
python3 "$S/vbmeta_inspect.py" "$OUT"
echo
echo "=== 说明 ==="
echo "改了 flags 之后 vbmeta 的签名就失效了；解锁状态下 bootloader 认这个 flag，"
echo "这正是 'fastboot --disable-verification flash vbmeta' 干的事。"
echo "刷入命令：fastboot flash vbmeta <out.img>"