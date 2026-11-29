#!/bin/bash
# 构建 thor 裸机 stage0 载荷，并把 full mainline Image + 我们的 DTB 内嵌进去
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
L="$S/loader"
O=/mnt/f/thor/work/dts-mainline/out
W=/home/builder/thor-mainline/stage0
CC=aarch64-linux-gnu-gcc
LD=aarch64-linux-gnu-ld
OC=aarch64-linux-gnu-objcopy
IMG="$O/boot/Image-thor"
DTB="$O/sm8475-xiaomi-thor.dtb"

rm -rf "$W"; mkdir -p "$W"
[ -f "$IMG" ] || { echo "缺 $IMG"; exit 1; }
[ -f "$DTB" ] || { echo "缺 $DTB"; exit 1; }
echo "=== 输入 ==="
echo "  Image : $(stat -c%s "$IMG") 字节"
echo "  DTB   : $(stat -c%s "$DTB") 字节"

echo "=== ① 汇编头部（内含 Image/DTB）==="
$CC -c -o "$W/head.o" "$L/loader_head.S" \
    -DIMG_FILE="\"$IMG\"" -DDTB_FILE="\"$DTB\"" || exit 1
echo "  head.o = $(stat -c%s "$W/head.o") 字节"

echo "=== ② C 主体 ==="
$CC -c -O2 -o "$W/loader.o" "$L/loader.c" \
    -ffreestanding -fno-builtin -fno-stack-protector \
    -mgeneral-regs-only -march=armv8-a -mno-outline-atomics \
    -fno-pic -fno-common || exit 1
echo "  loader.o = $(stat -c%s "$W/loader.o") 字节"

echo "=== ③ 链接 + 取 flat binary ==="
$LD -T "$L/loader.ld" -nostdlib -static -o "$W/stage0.elf" \
    "$W/head.o" "$W/loader.o" || exit 1
$OC -O binary "$W/stage0.elf" "$W/stage0.bin" || exit 1
echo "  stage0.bin = $(stat -c%s "$W/stage0.bin") 字节"

echo "=== ④ 校验头部（必须和真 Image 同构）==="
python3 - "$W/stage0.bin" <<'PY'
import sys, struct
p = sys.argv[1]
blob = open(p,'rb').read()
d = blob[:64]
c0, c1 = struct.unpack('<II', d[0:8])
to, isz, fl = struct.unpack('<QQQ', d[8:32])
magic, res5 = struct.unpack('<II', d[56:64])
imm = c1 & 0x03ffffff
if imm & 0x02000000: imm -= 0x04000000
tgt = 4 + imm * 4          # code1 的位置是 4
print(f"  code0=0x{c0:08x} (真 Image: 0xd503201f)")
print(f"  code1=0x{c1:08x} -> b {tgt:+#x}  (应落在头部之后不远处)")
print(f"  text_offset=0x{to:x} image_size=0x{isz:x} (文件 {len(blob):#x})")
print(f"  flags=0x{fl:x} magic=0x{magic:08x}")
ok = (c0 == 0xd503201f and magic == 0x644d5241 and isz == len(blob) and to == 0)
print("  => " + ("OK" if ok else "!! 不一致 !!"))
print(f"  b 目标处字节 = {blob[tgt:tgt+4].hex()}")
sys.exit(0 if ok else 1)
PY
[ $? -eq 0 ] || exit 1

echo "=== ⑤ 反汇编前 12 条（确认入口桩正确）==="
aarch64-linux-gnu-objdump -d --start-address=0 --stop-address=0x60 "$W/stage0.elf" | sed -n '7,30p'

echo "=== ⑥ 打包成 v4 boot.img（内核槽 = 裸机载荷）==="
cp -f /home/builder/thor-mainline/e1test/ir.cpio.gz "$W/tiny.cpio.gz" 2>/dev/null
[ -f "$W/tiny.cpio.gz" ] || python3 "$S/mkcpio.py" "$W" "$W/e.cpio" >/dev/null 2>&1 || true
python3 "$S/bootimg_pack.py" --kernel "$W/stage0.bin" \
  --ramdisk "$W/tiny.cpio.gz" \
  --cmdline "console=tty0 ignore_loglevel loglevel=8" \
  --header-version 4 --page-size 4096 \
  --output "$O/boot/thor-boot-stage0.img" || exit 1
python3 "$S/verify_bootimg.py" "$O/boot/thor-boot-stage0.img" | tail -6
ls -l "$O/boot/thor-boot-stage0.img"