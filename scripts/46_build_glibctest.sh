#!/bin/bash
# 极简验证：glibc 静态 init 能不能在 initramfs 里活下来
set -o pipefail
W=/home/builder/thor-mainline/glibctest
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
rm -rf "$W"; mkdir -p "$W/root"/{proc,sys,dev,tmp}
aarch64-linux-gnu-gcc -static -O2 -o "$W/root/init" "$S/45_init_glibc_test.c" || exit 1
chmod +x "$W/root/init"
python3 "$S/mkcpio.py" "$W/root" "$W/ir.cpio"
gzip -9 -f "$W/ir.cpio"
python3 "$S/bootimg_pack.py" \
  --kernel "$O/boot/Image-thor" \
  --ramdisk "$W/ir.cpio.gz" \
  --cmdline "console=tty0 loglevel=7 ignore_loglevel panic=10 PMOS_NOSPLASH" \
  --header-version 4 --page-size 4096 \
  --output "$O/boot/thor-boot-glibctest.img"
echo "built: $(stat -c%s "$O/boot/thor-boot-glibctest.img") bytes"