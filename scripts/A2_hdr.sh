#!/bin/bash
O=/mnt/f/thor/work/dts-mainline/out/boot
for f in Image-slim; do
  echo "=== $f 前 64 字节 ==="
  xxd -l 64 "$O/$f"
  echo
  echo "  size=$(stat -c%s "$O/$f")"
  python3 - "$O/$f" <<'PY'
import sys,struct
d=open(sys.argv[1],'rb').read(64)
c0,c1=struct.unpack('<II',d[0:8])
to,isz,fl=struct.unpack('<QQQ',d[8:32])
magic,res5=struct.unpack('<II',d[56:64])
print(f"  code0=0x{c0:08x} code1=0x{c1:08x}")
print(f"  text_offset=0x{to:x} image_size=0x{isz:x} flags=0x{fl:x}")
print(f"  magic=0x{magic:08x} res5=0x{res5:x}")
# 解读 code1 的 b 指令目标
imm=c1 & 0x03ffffff
if imm & 0x02000000: imm -= 0x04000000
print(f"  code1 = b {imm*4:+#x} (相对 code1 下一条指令)")
PY
done