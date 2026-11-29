#!/bin/bash
V=/mnt/f/thor/work/dts-mainline/dt/device/thor-fdt.dts
echo "=== vendor tlmm node ==="
grep -n -A25 'pinctrl@f100000' "$V" | head -40
echo
echo "=== mainline sm8450 tlmm node ==="
sed -n '3708,3725p' /mnt/f/thor/work/kernels/linux-6.14/arch/arm64/boot/dts/qcom/sm8450.dtsi