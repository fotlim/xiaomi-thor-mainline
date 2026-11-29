#!/bin/bash
K=/home/builder/thor-mainline/linux
echo "=== gcc-sm8450.c 里定义的 GDSC 名字 ==="
grep -n "GDSC(" "$K/drivers/clk/qcom/gcc-sm8450.c" | head -30
echo
echo "=== sm8450.dtsi 里 gcc 的 power-controller 子节点 ==="
grep -n -A3 "power-controller@" "$K/arch/arm64/boot/dts/qcom/sm8450.dtsi" | grep -E "power-controller@|reg =|#power" | head -40
echo
echo "=== sm8450.dtsi 里 ufs_mem_hc 节点全文 ==="
awk '/ufs_mem_hc: ufshc@/,/^\t\t};/' "$K/arch/arm64/boot/dts/qcom/sm8450.dtsi" | head -45
echo
echo "=== dt-bindings 里 UFS 相关 GDSC 宏 ==="
grep -rn "UFS_PHY_GDSC\|UFS_CARD_GDSC" "$K/include/dt-bindings/clock/qcom,sm8450-gcc.h" | head