#!/bin/bash
# 给 ufs_qcom_init 打上 THORSTEP 标记并重编内核
set -o pipefail
export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-
K=/home/builder/thor-mainline/linux
O=/mnt/f/thor/work/dts-mainline/out
cd "$K" || exit 1

F=drivers/ufs/host/ufs-qcom.c
[ -f "$F.orig-thor" ] || cp -f "$F" "$F.orig-thor"
cp -f "$F.orig-thor" "$F"
python3 /mnt/f/thor/work/dts-mainline/scripts/Z32_marksteps.py "$F" || exit 1

echo "=== 编译 ==="
make O=build -j"$(nproc)" Image 2>&1 | tail -3
cp -f build/arch/arm64/boot/Image "$O/boot/Image-thor-step"
ls -l "$O/boot/Image-thor-step"