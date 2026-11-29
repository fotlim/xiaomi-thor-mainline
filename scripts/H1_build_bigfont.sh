#!/bin/bash
# 打开大号控制台字体 FONT_TER16x32（16x32 像素/字符）
set -o pipefail
export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-
K=/home/builder/thor-mainline/linux
O=/mnt/f/thor/work/dts-mainline/out
CFG="$K/build/.config"
cd "$K" || exit 1
S=scripts/config

"$S" --file "$CFG" --enable FONTS
"$S" --file "$CFG" --enable FONT_TER16x32
"$S" --file "$CFG" --enable FONT_10x18
"$S" --file "$CFG" --enable FONT_8x16
make O=build olddefconfig 2>&1 | tail -2

echo "=== 字体确认 ==="
grep -E '^CONFIG_FONT' "$CFG"

echo "=== 编译 ==="
make O=build -j"$(nproc)" Image 2>&1 | tail -4
cp -f build/arch/arm64/boot/Image "$O/boot/Image-thor-bigfont"
ls -l "$O/boot/Image-thor-bigfont"