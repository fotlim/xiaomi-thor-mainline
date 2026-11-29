#!/bin/bash
# ZDI: 对新 DTS 跑 dtbs_check（验证今天加的 ADC 节点符合 binding）
set -o pipefail
K=/mnt/f/thor/work/kernels/linux-6.14
O=/mnt/f/thor/work/dts-mainline/out
export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-

cd "$K" || exit 1
cp -f "$O/sm8475-xiaomi-thor.dts" arch/arm64/boot/dts/qcom/sm8475-xiaomi-thor.dts

echo "=== dtbs_check（只跑我们的板子）==="
make -j4 CHECK_DTBS=y qcom/sm8475-xiaomi-thor.dtb 2>&1 | tail -40