#!/bin/bash
set -o pipefail
export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-
K=/home/builder/thor-mainline/linux
O=/mnt/f/thor/work/dts-mainline/out
CFG="$K/build/.config"
cd "$K" || exit 1

echo "=== 用 sed 直接打开大字体 ==="
sed -i 's/^# CONFIG_FONT_TER16x32 is not set/CONFIG_FONT_TER16x32=y/' "$CFG"
sed -i 's/^# CONFIG_FONT_SUN12x22 is not set/CONFIG_FONT_SUN12x22=y/' "$CFG"
grep -n "FONT_TER16x32\|FONT_SUN12x22" "$CFG"

echo "=== olddefconfig ==="
make O=build olddefconfig 2>&1 | tail -2
echo "=== 结果 ==="
grep -n "FONT_TER16x32\|FONT_SUN12x22" "$CFG"

echo "=== 编译 ==="
make O=build -j"$(nproc)" Image 2>&1 | tail -3
cp -f build/arch/arm64/boot/Image "$O/boot/Image-thor-bigfont"
ls -l "$O/boot/Image-thor-bigfont"
echo "=== 产物里是否含 TER16x32 字体符号 ==="
aarch64-linux-gnu-nm build/vmlinux 2>/dev/null | grep -i "ter16x32\|font_ter" | head