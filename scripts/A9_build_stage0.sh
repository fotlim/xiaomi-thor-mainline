#!/bin/bash
# 用法: A9_build_stage0.sh <ACT 0..3> <minimal|full>
#   minimal: 载荷里只有加载器（~100KB）
#   full   : 载荷里含 46.9MB 主线 Image + 我们的 DTB
set -o pipefail
ACT=$1
MODE=${2:-minimal}
S=/mnt/f/thor/work/dts-mainline/scripts
L="$S/loader"
O=/mnt/f/thor/work/dts-mainline/out
W=/home/builder/thor-mainline/stage0-act$ACT
CC=aarch64-linux-gnu-gcc
LD=aarch64-linux-gnu-ld
OC=aarch64-linux-gnu-objcopy
OUT="$O/boot/thor-boot-s0-act${ACT}-${MODE}.img"

case "$ACT" in 0|1|2|3|4|6|7|8|9|10) ;; *) echo "ACT 只能是 0..4 / 6..10"; exit 1;; esac

rm -rf "$W"; mkdir -p "$W"

DEFS=()
if [ "$MODE" = "full" ]; then
	IMG="$O/boot/Image-thor"
	DTB="${3:-$O/sm8475-xiaomi-thor.dtb}"
	[ -f "$IMG" ] || { echo "缺 $IMG"; exit 1; }
	[ -f "$DTB" ] || { echo "缺 $DTB"; exit 1; }
	DEFS+=("-DIMG_FILE=\"$IMG\"")
	DEFS+=("-DDTB_FILE=\"$DTB\"")
fi

echo "=== 构建 ACT=$ACT MODE=$MODE ==="
[ -n "${DTB:-}" ] && echo "  DTB = $DTB ($(stat -c%s "$DTB") 字节)"
$CC -c -o "$W/head.o" "$L/loader_head.S" "${DEFS[@]}" || exit 1
$CC -c -O2 -o "$W/loader.o" "$L/loader.c" \
    -DACT=$ACT -ffreestanding -fno-builtin -fno-stack-protector \
    -mgeneral-regs-only -march=armv8-a -mno-outline-atomics \
    -fno-pic -fno-common || exit 1
$LD -T "$L/loader.ld" -nostdlib -static -o "$W/stage0.elf" \
    "$W/head.o" "$W/loader.o" || exit 1
$OC -O binary "$W/stage0.elf" "$W/stage0.bin" || exit 1
# objcopy 会裁掉尾部只靠对齐产生的空段，这里补零到 __blob_size，保证 image_size == 文件大小
BLOB=$((16#$(aarch64-linux-gnu-nm "$W/stage0.elf" | awk '/__blob_size/{print $1}')))
truncate -s "$BLOB" "$W/stage0.bin"
echo "  载荷 = $(stat -c%s "$W/stage0.bin") 字节（__blob_size=0x$(printf %x $BLOB)）"

echo "=== 头部校验 ==="
python3 - "$W/stage0.bin" <<'PY'
import sys, struct
blob = open(sys.argv[1],'rb').read()
d = blob[:64]
c0, c1 = struct.unpack('<II', d[0:8])
to, isz, fl = struct.unpack('<QQQ', d[8:32])
magic, _ = struct.unpack('<II', d[56:64])
imm = c1 & 0x03ffffff
if imm & 0x02000000: imm -= 0x04000000
tgt = 4 + imm * 4
ok = (c0 == 0xd503201f and magic == 0x644d5241 and isz == len(blob) and to == 0)
print(f"  code0=0x{c0:08x} code1->b {tgt:+#x} text_offset=0x{to:x} image_size=0x{isz:x}")
print(f"  flags=0x{fl:x} magic=0x{magic:08x}  => {'OK' if ok else '不一致'}")
sys.exit(0 if ok else 1)
PY
[ $? -eq 0 ] || exit 1

echo "=== 关键代码确认（入口桩 / 首个调用）==="
aarch64-linux-gnu-objdump -d --start-address=0x40 --stop-address=0x60 "$W/stage0.elf" | sed -n '7,14p'
aarch64-linux-gnu-objdump -d "$W/stage0.elf" | sed -n '/<loader_main>:/,/^$/p' | head -12

echo "=== 打包 ==="
CPIO=${MODE_MIN_CPIO:-}
if [ ! -f "$W/tiny.cpio.gz" ]; then
  cp -f /home/builder/thor-mainline/e1test/ir.cpio.gz "$W/tiny.cpio.gz" 2>/dev/null || \
  { mkdir -p "$W/root"; printf '#!/bin/sh\n' > "$W/root/init"; chmod +x "$W/root/init"; \
    python3 "$S/mkcpio.py" "$W/root" "$W/t.cpio" >/dev/null && gzip -9 -f "$W/t.cpio" && \
    mv "$W/t.cpio.gz" "$W/tiny.cpio.gz"; }
fi
CMDLINE="console=tty0 ignore_loglevel loglevel=8"
[ "$ACT" = "3" ] || [ "$ACT" = "4" ] && CMDLINE="$CMDLINE panic=10"
python3 "$S/bootimg_pack.py" --kernel "$W/stage0.bin" \
  --ramdisk "$W/tiny.cpio.gz" --cmdline "$CMDLINE" \
  --header-version 4 --page-size 4096 --output "$OUT" || exit 1
python3 "$S/verify_bootimg.py" "$OUT" | tail -5
ls -l "$OUT"