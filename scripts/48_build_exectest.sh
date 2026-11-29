#!/bin/bash
# 用裸机 init exec glibc 程序，测 glibc 静态程序能不能在 initramfs 里跑
set -o pipefail
W=/home/builder/thor-mainline/exectest
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
rm -rf "$W"; mkdir -p "$W/root"
aarch64-linux-gnu-gcc -nostdlib -static -O2 -fno-stack-protector -o "$W/root/init" "$S/47_init_exec.c" || exit 1
# glibc 静态测试程序（沿用 45 号源文件）
aarch64-linux-gnu-gcc -static -O2 -o "$W/root/glibc-hello" "$S/45_init_glibc_test.c" || exit 1
chmod +x "$W/root/init" "$W/root/glibc-hello"
ls -la "$W/root"
python3 "$S/mkcpio.py" "$W/root" "$W/ir.cpio"
gzip -9 -f "$W/ir.cpio"
python3 "$S/bootimg_pack.py" --kernel "$O/boot/Image-thor" --ramdisk "$W/ir.cpio.gz" \
  --cmdline "console=tty0 loglevel=7 ignore_loglevel panic=10 PMOS_NOSPLASH" \
  --header-version 4 --page-size 4096 --output "$O/boot/thor-boot-exectest.img"
echo "built $(stat -c%s "$O/boot/thor-boot-exectest.img") bytes"