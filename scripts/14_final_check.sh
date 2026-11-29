#!/bin/bash
# 重建 + 重跑 dtbs_check（补丁生效后的最终验证）
set -o pipefail
K=/home/builder/thor-mainline/linux
cd "$K" || exit 1
export ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu-
export PATH=/home/builder/.local/bin:$PATH
OUT=/mnt/f/thor/work/dts-mainline/out

echo "=== rebuild thor ==="
make O=build -j"$(nproc)" qcom/sm8475-xiaomi-thor.dtb 2>&1 | tail -3
build/scripts/dtc/dtc -I dtb -O dts build/arch/arm64/boot/dts/qcom/sm8475-xiaomi-thor.dtb \
    -o "$OUT/thor-mine.dts" 2>"$OUT/thor-mine.err"
echo "decompile ok size=$(stat -c%s "$OUT/thor-mine.dts")  warnings=$(grep -c Warning "$OUT/thor-mine.err")"

echo "=== dtbs_check ==="
make O=build -j"$(nproc)" CHECK_DTBS=1 qcom/sm8475-xiaomi-thor.dtb \
  2>&1 | tee "$OUT/dtbs_check-thor-final.log" | grep -v '^  ' | tail -30
echo "=== 统计 ==="
echo "总错误行: $(grep -c 'dtb:' "$OUT/dtbs_check-thor-final.log")"
echo "freq-domain(平台既有): $(grep -c 'freq-domain' "$OUT/dtbs_check-thor-final.log")"
echo "其他: $(grep 'dtb:' "$OUT/dtbs_check-thor-final.log" | grep -v 'freq-domain' | wc -l)"