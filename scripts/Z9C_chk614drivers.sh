#!/bin/bash
K=/mnt/f/thor/work/kernels/linux-6.14
cd "$K" || exit 1

echo "=== .c/.h/Kconfig files mentioning sm8475 (drivers only) ==="
grep -rIl sm8475 drivers include 2>/dev/null | head -20

echo
echo "=== SM8475 in clk/pinctrl Kconfig ==="
grep -rn 'SM8475\|SM8475' drivers/clk/qcom/Kconfig drivers/pinctrl/qcom/Kconfig 2>/dev/null | head -10

echo
echo "=== compatible strings used by our DTS (first 40) ==="
grep -o 'qcom,sm8475[a-z0-9-]*' /mnt/f/thor/work/dts-mainline/out/sm8475-xiaomi-thor.dts | sort -u | head -20

echo
echo "=== what compatible fallbacks does sm8475.dtsi use ==="
grep -o 'compatible = "[^"]*"' "$K/arch/arm64/boot/dts/qcom/sm8475.dtsi" | sort -u | head -20