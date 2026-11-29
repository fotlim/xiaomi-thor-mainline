#!/bin/bash
K=/mnt/f/thor/work/kernels/linux-6.14
echo "=== does msm pinctrl driver touch clocks at all? ==="
grep -n 'clk\|clock' "$K/drivers/pinctrl/qcom/pinctrl-msm.c" | head -15
echo
echo "=== tlmm clock in gcc-sm8450.c ==="
grep -n 'tlmm' "$K/drivers/clk/qcom/gcc-sm8450.c" | head -10
echo
echo "=== tlmm node clocks in sm8450.dtsi (should be none) ==="
sed -n '3708,3720p' "$K/arch/arm64/boot/dts/qcom/sm8450.dtsi" | grep -n 'clocks\|clock-names' || echo "  (no clocks property)"
echo
echo "=== vendor: any tlmm clock ref? ==="
grep -n -i 'tlmm.*clk\|gp1_clk\|gcc_tlmm' /mnt/f/thor/work/dts-mainline/dt/device/thor-fdt.dts | head -10