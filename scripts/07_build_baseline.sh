#!/bin/bash
# 用现成 diting 验证工具链（同时也建立 dtbs_check 基线）
set -o pipefail
K=/home/builder/thor-mainline/linux
cd "$K" || exit 1

echo "=== host tools ==="
for t in gcc flex bison make bc; do printf "%-6s " "$t"; command -v $t || echo MISSING; done
python3 -c "import dtschema; print('dtschema', dtschema.__version__)" 2>&1 | head -2

export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-
echo "=== defconfig ==="
make O=build defconfig 2>&1 | tail -3

echo "=== build diting.dtb (baseline) ==="
time make O=build -j"$(nproc)" qcom/sm8475-xiaomi-diting.dtb 2>&1 | tail -15
ls -la build/arch/arm64/boot/dts/qcom/sm8475-xiaomi-diting.dtb 2>&1