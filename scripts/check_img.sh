#!/bin/bash
# check_img.sh: 确认新内核里到底有没有 dispcc/gpucc/msm/panel 驱动
O=/mnt/f/thor/work/dts-mainline/out/boot
for i in 614tm 614drm 614pnl 614dsp 614dsp2; do
	f="$O/Image-thor-$i"
	[ -f "$f" ] || continue
	printf '%-8s size=%-10s md5=%s  dispcc=%s gpucc=%s mdss=%s panel=%s\n' \
		"$i" "$(stat -c%s "$f")" "$(md5sum "$f" | cut -c1-8)" \
		"$(strings "$f" | grep -c 'sm8450-dispcc')" \
		"$(strings "$f" | grep -c 'sm8450-gpucc')" \
		"$(strings "$f" | grep -c 'qcom,sm8450-mdss')" \
		"$(strings "$f" | grep -c 'xiaomi,l1-38-0c-0a')"
done