#!/bin/bash
# 重建本地测试 dtb + v2 镜像（含 msm-id/board-id 与 /memory）
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
bash "$S/25_local_dtb.sh" | tail -12
echo
echo "=== 重打 v2-local ==="
CMDLINE="console=tty0 loglevel=7 ignore_loglevel panic=10 PMOS_NOSPLASH"
python3 "$S/bootimg_pack.py" \
  --kernel "$O/boot/Image-thor" \
  --ramdisk "$O/boot/initramfs-thor.cpio.gz" \
  --dtb "$O/local/thor-local.dtb" \
  --cmdline "$CMDLINE" --header-version 2 --page-size 4096 \
  --kernel-addr 0x80008000 --ramdisk-addr 0x81000000 --tags-addr 0x80000100 \
  --output "$O/boot/thor-boot-v2-local.img"
python3 "$S/verify_bootimg.py" "$O/boot/thor-boot-v2-local.img" | tail -4
echo "=== 本地 dtb 里的 memory/msm-id ==="
build=/home/builder/thor-mainline/linux/build
$build/scripts/dtc/dtc -I dtb -O dts "$O/local/thor-local.dtb" 2>/dev/null | grep -A3 -E 'msm-id|^\tmemory \{' | head -12