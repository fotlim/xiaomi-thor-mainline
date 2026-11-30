#!/bin/bash
# check_dispcc2.sh: 查这次构建的临时树里 dispcc 到底有没有编进去
T=/dev/shm/linux-6.14
IMG=/mnt/f/thor/work/dts-mainline/out/boot/Image-thor-614dsp

echo "=== 临时树的 .config ==="
if [ -d "$T" ]; then
	grep -E 'SM_DISPCC_8450|SM_GPUCC_8450|SM_GCC_8450' "$T/.config"
	echo "--- 目标文件 ---"
	ls -l "$T/drivers/clk/qcom/dispcc-sm8450.o" 2>/dev/null || echo "dispcc-sm8450.o 不存在"
	ls -l "$T/drivers/clk/qcom/gpucc-sm8450.o" 2>/dev/null || echo "gpucc-sm8450.o 不存在"
else
	echo "临时树已经没了"
fi

echo
echo "=== Image 里的字符串 ==="
for s in sm8450-dispcc sm8475-dispcc disp_cc-sm8450 dispcc; do
	printf '%-18s %s\n' "$s" "$(strings "$IMG" | grep -c "$s")"
done