#!/bin/bash
# 用「去掉 regulators-1 电压约束」的 DTS 重编 DTB
set -o pipefail
export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-
K=/home/builder/thor-mainline/linux
O=/mnt/f/thor/work/dts-mainline/out
D=$K/arch/arm64/boot/dts/qcom/sm8475-xiaomi-thor.dts

cd "$K" || exit 1

# 备份原始（只备份一次）
[ -f "$O/sm8475-xiaomi-thor.dts.orig" ] || cp -f "$O/sm8475-xiaomi-thor.dts" "$O/sm8475-xiaomi-thor.dts.orig"

# 生成变体并放回树里
python3 /mnt/f/thor/work/dts-mainline/scripts/Z14_stripvolt.py "$O/sm8475-xiaomi-thor.dts.orig" "$O/sm8475-xiaomi-thor-novolt.dts" || exit 1
cp -f "$O/sm8475-xiaomi-thor-novolt.dts" "$D"

echo "=== 编译 DTB ==="
make O=build qcom/sm8475-xiaomi-thor.dtb 2>&1 | tail -5
cp -f build/arch/arm64/boot/dts/qcom/sm8475-xiaomi-thor.dtb "$O/thor-novolt.dtb" || exit 1
ls -l "$O/thor-novolt.dtb"
python3 /mnt/f/thor/work/dts-mainline/scripts/Z10_dtbcheck.py "$O/thor-novolt.dtb"