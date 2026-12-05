#!/bin/bash
# chk_gpu.sh: 检查内核是否包含 a730 支持
IMG=${1:-/mnt/f/thor/work/dts-mainline/out/boot/Image-thor-614bn2}
for s in "gmu_gen70000.bin" "a730_zap.mdt" "qcom,adreno-730.1" "a730_sqe.fw"; do
	n=$(grep -c "$s" "$IMG" 2>/dev/null)
	echo "$s: ${n:-0}"
done