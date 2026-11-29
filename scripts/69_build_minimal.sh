#!/bin/bash
# 终极对照：只有 5KB init（hold 永远），没有任何额外文件
set -o pipefail
W=/home/builder/thor-mainline/minimal
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
rm -rf "$W"; mkdir -p "$W/root"
aarch64-linux-gnu-gcc -nostdlib -static -O2 -fno-stack-protector -o "$W/root/init" "$S/65_init_bigtest.c" || exit 1
chmod +x "$W/root/init"
ls -la "$W/root"
python3 "$S/mkcpio.py" "$W/root" "$W/ir.cpio"
gzip -9 -f "$W/ir.cpio"
cpio -itv < "$W/ir.cpio" 2>&1 | head -5 || true
python3 "$S/bootimg_pack.py" --kernel "$O/boot/Image-thor" --ramdisk "$W/ir.cpio.gz" \
  --cmdline "console=tty0 loglevel=7 ignore_loglevel panic=10 PMOS_NOSPLASH" \
  --header-version 4 --page-size 4096 --output "$O/boot/thor-boot-minimal.img"
echo "built: $(stat -c%s "$O/boot/thor-boot-minimal.img") bytes  initramfs=$(stat -c%s "$W/ir.cpio.gz")"