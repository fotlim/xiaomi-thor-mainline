#!/bin/bash
# dump_adsp_region.sh: 打印 vendor reserved-memory 里 adsp / smem / 相关区域的 reg
for d in /tmp/livedt/reserved-memory/adsp_region@* /tmp/livedt/reserved-memory/smem* \
	/tmp/livedt/reserved-memory/adsp_heap_region /tmp/livedt/reserved-memory/cnss_wlan_region; do
	if [ -d "$d" ]; then
		echo "--- $(basename "$d")"
		for f in reg no-map label reusable; do
			if [ -f "$d/$f" ]; then
				echo -n "   $f = 0x"; xxd -p "$d/$f" | tr -d '\n'; echo
			fi
		done
	fi
done

echo
echo "=== 主线 sm8450.dtsi 里 adsp_mem / smem ==="
grep -n -B2 -A6 'adsp_mem:' /mnt/f/thor/work/kernels/linux-6.14/arch/arm64/boot/dts/qcom/sm8450.dtsi | head -20
grep -n 'smem@\|smem:' /mnt/f/thor/work/kernels/linux-6.14/arch/arm64/boot/dts/qcom/sm8450.dtsi | head -5