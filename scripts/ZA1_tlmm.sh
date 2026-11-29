#!/bin/bash
Q=/mnt/f/thor/work/kernels/linux-6.14/arch/arm64/boot/dts/qcom
echo "=== tlmm node in sm8475.dtsi ==="
grep -n -A12 'tlmm' "$Q/sm8475.dtsi"
echo
echo "=== our dts references to tlmm / pinctrl ==="
grep -n 'tlmm\|pinctrl-' /mnt/f/thor/work/dts-mainline/out/sm8475-xiaomi-thor.dts
echo
echo "=== sm8450 tlmm compatible in 6.14 dtsi ==="
grep -n -A8 'tlmm:' "$Q/sm8450.dtsi" | head -14
echo
echo "=== pinctrl driver match tables ==="
grep -n 'sm8450\|sm8475' /mnt/f/thor/work/kernels/linux-6.14/drivers/pinctrl/qcom/pinctrl-sm8450.c | head -5