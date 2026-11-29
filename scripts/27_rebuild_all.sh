#!/bin/bash
# 重编内核（pstore）+ 新 initramfs（自动重启）+ 重打包（v2 用本地 dtb，带 panic=10）
set -o pipefail
K=/home/builder/thor-mainline/linux
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
cd "$K" || exit 1
export ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu-

bash "$S/26_pstore_config.sh" || exit 1

echo "=== 增量重编 Image ==="
time make O=build -j"$(nproc)" Image 2>&1 | tail -6
cp -f build/arch/arm64/boot/Image "$O/boot/Image-thor"
echo "Image: $(stat -c%s "$O/boot/Image-thor") bytes"

bash "$S/22_build_initramfs.sh" | tail -3

echo "=== 重打包 ==="
CMDLINE="console=tty0 loglevel=7 ignore_loglevel panic=10 PMOS_NOSPLASH"
python3 "$S/bootimg_pack.py" \
  --kernel "$O/boot/Image-thor" \
  --ramdisk "$O/boot/initramfs-thor.cpio.gz" \
  --dtb "$O/local/thor-local.dtb" \
  --cmdline "$CMDLINE" --header-version 2 --page-size 4096 \
  --kernel-addr 0x80008000 --ramdisk-addr 0x81000000 --tags-addr 0x80000100 \
  --output "$O/boot/thor-boot-v2-local.img"

python3 "$S/bootimg_pack.py" \
  --kernel "$O/boot/Image-thor" \
  --ramdisk "$O/boot/initramfs-thor.cpio.gz" \
  --cmdline "$CMDLINE" --header-version 4 --page-size 4096 \
  --output "$O/boot/thor-boot-v4.img"

python3 "$S/verify_bootimg.py" "$O/boot/thor-boot-v2-local.img" "$O/boot/thor-boot-v4.img"