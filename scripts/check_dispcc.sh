#!/bin/bash
# check_dispcc.sh: 看 dispcc/gpucc 驱动的 compatible 和镜像里到底有没有
K=/mnt/f/thor/work/kernels/linux-6.14
IMG=/mnt/f/thor/work/dts-mainline/out/boot/Image-thor-614dsp

echo "=== dispcc-sm8450.c 的 of_match ==="
grep -B2 -A4 'of_device_id.*dispcc\|compatible = "qcom,dispcc' "$K/drivers/clk/qcom/dispcc-sm8450.c" | head -12

echo
echo "=== gpucc-sm8450.c（如果存在）==="
ls "$K/drivers/clk/qcom/" | grep -i 'gpucc.*8450\|dispcc.*8450'

echo
echo "=== Kconfig 里这两个符号的依赖 ==="
grep -A6 '^config SM_DISPCC_8450' "$K/drivers/clk/qcom/Kconfig"
grep -A6 '^config SM_GPUCC_8450' "$K/drivers/clk/qcom/Kconfig"

echo
echo "=== 镜像里搜各种写法 ==="
for s in dispcc-sm8450 gpucc-sm8450 dispcc_sm8450 gpucc_sm8450; do
	printf '%-18s %s\n' "$s" "$(strings "$IMG" | grep -c "$s")"
done