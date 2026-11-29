#!/bin/bash
# 用瘦内核当 stage1，套上已验证的裸机 kexec initramfs（含压缩的完整 Image + 我们的 DTB + stage2）
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
SLIM=/home/builder/thor-mainline/build-slim/arch/arm64/boot/Image
IR=/home/builder/thor-mainline/barekexec3/ir.cpio.gz

ls -la "$SLIM" "$IR" || exit 1
cp -f "$SLIM" "$O/boot/Image-slim"
python3 "$S/bootimg_pack.py" --kernel "$O/boot/Image-slim" --ramdisk "$IR" \
  --cmdline "console=tty0 loglevel=7 ignore_loglevel panic=10 PMOS_NOSPLASH" \
  --header-version 4 --page-size 4096 --output "$O/boot/thor-boot-slimkexec.img"
python3 "$S/verify_bootimg.py" "$O/boot/thor-boot-slimkexec.img" | tail -3
echo "slim kernel: $(stat -c%s "$SLIM") bytes ; initramfs: $(stat -c%s "$IR") bytes"
echo "final image: $(stat -c%s "$O/boot/thor-boot-slimkexec.img") bytes"