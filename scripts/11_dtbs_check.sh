#!/bin/bash
# L1：dtbs_check（binding schema 校验）
set -o pipefail
K=/home/builder/thor-mainline/linux
cd "$K" || exit 1
export ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu-
export PATH=$HOME/.local/bin:$PATH

OUT=/mnt/f/thor/work/dts-mainline/out

echo "=== dt-validate 单板校验：sm8475-xiaomi-thor ==="
make O=build -j"$(nproc)" CHECK_DTBS=1 qcom/sm8475-xiaomi-thor.dtb \
  2>&1 | tee "$OUT/dtbs_check-thor.log" | tail -40
echo "check exit=${PIPESTATUS[0]}"
echo
echo "=== 已知基线：diting（同 SoC 兄弟板）也跑一遍做对照 ==="
make O=build -j"$(nproc)" CHECK_DTBS=1 qcom/sm8475-xiaomi-diting.dtb \
  2>&1 | tee "$OUT/dtbs_check-diting.log" | tail -12
echo "baseline exit=${PIPESTATUS[0]}"