#!/bin/bash
# 打包 thor 的两种 boot 镜像
#   ① v2：kernel + ramdisk + **我们的 dtb**（能让 ABL 用上我们的设备树）
#   ② v4：kernel + ramdisk（dtb 仍在 vendor_boot，作为兜底冒烟测试）
set -o pipefail
O=/mnt/f/thor/work/dts-mainline/out
S=/mnt/f/thor/work/dts-mainline/scripts
K=/home/builder/thor-mainline/linux

ls -la "$O/boot/" || exit 1

CMDLINE="console=tty0 loglevel=7 ignore_loglevel PMOS_NOSPLASH"

echo "=== ① v2 image（内嵌我们的 dtb）==="
python3 "$S/bootimg_pack.py" \
  --kernel "$O/boot/Image-thor" \
  --ramdisk "$O/boot/initramfs-thor.cpio.gz" \
  --dtb "$O/sm8475-xiaomi-thor.dtb" \
  --cmdline "$CMDLINE" \
  --header-version 2 --page-size 4096 \
  --kernel-addr 0x80008000 --ramdisk-addr 0x81000000 --tags-addr 0x80000100 \
  --output "$O/boot/thor-boot-v2.img"

echo "=== ② v4 image（不含 dtb，用 vendor_boot 的 DT）==="
python3 "$S/bootimg_pack.py" \
  --kernel "$O/boot/Image-thor" \
  --ramdisk "$O/boot/initramfs-thor.cpio.gz" \
  --cmdline "$CMDLINE" \
  --header-version 4 --page-size 4096 \
  --output "$O/boot/thor-boot-v4.img"

echo "=== 产物校验（用自写解析器回读头部）==="
python3 /mnt/f/thor/work/dts-mainline/scripts/boothdr.py "$O/boot/thor-boot-v2.img"
echo
python3 /mnt/f/thor/work/dts-mainline/scripts/boothdr.py "$O/boot/thor-boot-v4.img"
ls -la "$O/boot/"