#!/bin/bash
K=/mnt/f/thor/work/kernels/linux-6.14
L=/tmp/livedt

echo "=== vendor live-DT 里的 /hypervisor 节点 ==="
if [ -d "$L/hypervisor" ]; then
	ls "$L/hypervisor"
	echo "--- 属性 ---"
	for f in "$L"/hypervisor/*; do
		[ -f "$f" ] && { echo -n "$(basename $f) = 0x"; xxd -p "$f" | tr -d '\n' | head -c 100; echo; }
	done
else
	echo "无 hypervisor 节点"
fi

echo
echo "=== 找 gh_* / gunyah 相关节点 ==="
find "$L" -maxdepth 3 -iname '*gh*' -o -maxdepth 3 -iname '*gunyah*' 2>/dev/null | head -20

echo
echo "=== 主线 Gunyah / RM 驱动 ==="
ls "$K/drivers/virt/" 2>/dev/null | grep -iE 'gunyah|gh' 
ls "$K/drivers/firmware/qcom/" 2>/dev/null | grep -iE 'gunyah|gh|scm'
echo "--- virt/qcom 配置 ---"
for s in GUNYAH QCOM_QSEECOM QCOM_SCM; do
	line=$(grep -E "^CONFIG_${s}=" /var/tmp/kbuild/.config 2>/dev/null); [ -z "$line" ] && line=MISSING
	printf '%-18s %s\n' "$s" "$line"
done