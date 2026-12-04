#!/bin/bash
# chk_wdt.sh: 查看看门狗驱动/配置/DT 节点
K=/mnt/f/thor/work/kernels/linux-6.14
C=/var/tmp/kbuild/.config
echo "=== 配置 ==="
for s in QCOM_WDT ARM_SDEI_WATCHDOG QCOM_GCC_DISABLE; do
	line=$(grep -E "^CONFIG_${s}=" "$C" 2>/dev/null)
	if [ -z "$line" ]; then line="MISSING"; fi
	printf '%-24s %s\n' "$s" "$line"
done
echo
echo "=== 驱动是否存在 ==="
ls "$K/drivers/watchdog/qcom-wdt.c" 2>/dev/null
echo
echo "=== DT 节点（sm8450.dtsi）==="
grep -n -A8 'watchdog@' "$K/arch/arm64/boot/dts/qcom/sm8450.dtsi" | head -24