#!/bin/bash
# 编一个最小 initramfs：屏幕上一眼能看出"内核起来了 + 用的哪个 dtb"
set -o pipefail
W=/home/builder/thor-mainline/howto
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out/boot
mkdir -p "$W/root" "$O"
cd "$W" || exit 1

echo "=== 编译裸机 init ==="
aarch64-linux-gnu-gcc -nostdlib -static -O2 -fno-stack-protector \
    -o "$W/root/init" "$S/21_init.c" 2>&1 | head -20
echo "gcc exit=$?  size=$(stat -c%s "$W/root/init" 2>/dev/null)"
file "$W/root/init" 2>/dev/null

echo "=== 打 cpio + gzip ==="
python3 "$S/mkcpio.py" "$W/root" "$W/initramfs.cpio"
gzip -9 -f -k "$W/initramfs.cpio"
cp -f "$W/initramfs.cpio.gz" "$O/initramfs-thor.cpio.gz"
echo "initramfs: $(stat -c%s "$O/initramfs-thor.cpio.gz") bytes"
file "$O/initramfs-thor.cpio.gz"