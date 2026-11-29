#!/bin/bash
set -o pipefail
export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-
K=/home/builder/thor-mainline/linux
O=/mnt/f/thor/work/dts-mainline/out
cd "$K" || exit 1

cp -f build/.config "$O/config-with-sm8475.txt"

echo "=== 关掉 PINCTRL_SM8475 后 olddefconfig，对比差异 ==="
scripts/config --file build/.config --disable PINCTRL_SM8475
make O=build olddefconfig 2>&1 | tail -2
cp -f build/.config "$O/config-without-sm8475.txt"

diff "$O/config-with-sm8475.txt" "$O/config-without-sm8475.txt" | grep -E '^[<>]' | head -40
echo "=== 差异行数 ==="
diff "$O/config-with-sm8475.txt" "$O/config-without-sm8475.txt" | grep -cE '^[<>]'