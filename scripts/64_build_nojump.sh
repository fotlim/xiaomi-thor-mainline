#!/bin/bash
# 二分实验镜像：kexec_load 成功后不跳转（NO_JUMP）
set -o pipefail
K=/home/builder/thor-mainline/linux
W=/home/builder/thor-mainline/barekexec2
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
cd "$K" || exit 1

aarch64-linux-gnu-gcc -nostdlib -static -O2 -fno-stack-protector -I "$S" \
    -DNO_JUMP=1 -DINITRD_ADDR_UL=0xa610000000UL -DINITRD_MAX=0x2000000UL \
    -o "$W/root/init" "$S/54_init_kexec_bare.c" 2>&1 | head -5
echo "gcc exit=$? size=$(stat -c%s "$W/root/init" 2>/dev/null)"
chmod +x "$W/root/init"
python3 "$S/mkcpio.py" "$W/root" "$W/ir-nojump.cpio"
gzip -9 -f "$W/ir-nojump.cpio"
python3 "$S/bootimg_pack.py" --kernel "$O/boot/Image-thor" --ramdisk "$W/ir-nojump.cpio.gz" \
  --cmdline "console=tty0 loglevel=7 ignore_loglevel panic=10 PMOS_NOSPLASH" \
  --header-version 4 --page-size 4096 --output "$O/boot/thor-boot-nojump.img"
echo "built: $(stat -c%s "$O/boot/thor-boot-nojump.img") bytes"