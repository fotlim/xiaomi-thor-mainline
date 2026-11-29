#!/bin/bash
# 打开 CONFIG_PINCTRL_SM8475 —— sm8475-tlmm 一直没有驱动，导致 UFS 的 reset-gpio
# 和 uart7 的 pinctrl 全部 -EPROBE_DEFER。
set -o pipefail
export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-
K=/home/builder/thor-mainline/linux
O=/mnt/f/thor/work/dts-mainline/out
CFG="$K/build/.config"
cd "$K" || exit 1

scripts/config --file "$CFG" --enable PINCTRL_SM8475
make O=build olddefconfig 2>&1 | tail -2
echo "=== 确认 ==="
grep -E 'CONFIG_PINCTRL_SM8475|CONFIG_PINCTRL_SM8450=' "$CFG"

echo "=== 编译 ==="
make O=build -j"$(nproc)" Image 2>&1 | tail -3
cp -f build/arch/arm64/boot/Image "$O/boot/Image-thor-pin"
ls -l "$O/boot/Image-thor-pin"