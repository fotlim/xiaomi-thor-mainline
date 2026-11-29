#!/bin/bash
K=/home/builder/thor-mainline/linux
F="$K/drivers/clk/qcom/gcc-sm8450.c"
echo "=== gcc-sm8450.c 里所有 gdsc 相关定义 ==="
grep -n "struct gdsc\|gdsc\b" "$F" | head -40
echo
echo "=== 是否有 ufs 相关 gdsc ==="
grep -n -i -B2 -A6 "ufs" "$F" | grep -i -A6 "gdsc" | head -40
echo
echo "=== 文件里 GDSC 宏/数组 ==="
grep -n "GDSC\|gdscs\[\]" "$F" | head -20
echo
echo "=== gcc-sm8450.c 是否被 sm8450.dtsi 的 gcc 使用 ==="
grep -n "compatible = \"qcom,sm8450-gcc\"" "$K/arch/arm64/boot/dts/qcom/sm8450.dtsi"
grep -rn "sm8450-gcc" "$F" | head -3