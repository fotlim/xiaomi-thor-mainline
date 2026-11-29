#!/bin/bash
set -o pipefail
export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-
K=/home/builder/thor-mainline/linux
O=/mnt/f/thor/work/dts-mainline/out
CFG="$K/build/.config"
cd "$K" || exit 1
S=scripts/config

"$S" --file "$CFG" --set-val FONT_TER16x32 y
"$S" --file "$CFG" --set-val FONT_SUN12x22 y
"$S" --file "$CFG" --set-val FONT_10x18 y

echo "=== 写后立刻检查（olddefconfig 前）==="
grep -E "^CONFIG_FONT_TER16x32|^CONFIG_FONT_SUN12x22|^CONFIG_FONT_10x18" "$CFG"

make O=build olddefconfig 2>&1 | tail -2

echo "=== olddefconfig 后 ==="
grep -E "^CONFIG_FONT_TER16x32|^# CONFIG_FONT_TER16x32|^CONFIG_FONT_SUN12x22|^# CONFIG_FONT_SUN12x22|^CONFIG_FONT_10x18|^# CONFIG_FONT_10x18" "$CFG"

echo "=== 编译 ==="
make O=build -j"$(nproc)" Image 2>&1 | tail -3
cp -f build/arch/arm64/boot/Image "$O/boot/Image-thor-bigfont"
ls -l "$O/boot/Image-thor-bigfont"