#!/bin/bash
# 换一个"不会踩到 bootloader"的内核载入地址重打 v2（原厂 uefiplat 记录的载入点是 0xA8000000）
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
CMDLINE="console=tty0 loglevel=7 ignore_loglevel panic=10 PMOS_NOSPLASH"

python3 "$S/bootimg_pack.py" \
  --kernel "$O/boot/Image-thor" \
  --ramdisk "$O/boot/initramfs-thor.cpio.gz" \
  --dtb "$O/local/thor-local.dtb" \
  --cmdline "$CMDLINE" --header-version 2 --page-size 4096 \
  --kernel-addr 0xA8000000 --ramdisk-addr 0xB0000000 --tags-addr 0xA8000100 \
  --output "$O/boot/thor-boot-v2-ahi.img"
python3 "$S/verify_bootimg.py" "$O/boot/thor-boot-v2-ahi.img" | head -6