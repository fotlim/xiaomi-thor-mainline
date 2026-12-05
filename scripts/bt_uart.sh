#!/bin/bash
L=/tmp/livedt
echo "=== 找 bt_qca6490 的父节点（同目录的 serial/uart）==="
ls "$L/soc" | grep -iE 'serial@|uart|894000|99c000' | head -20
echo
echo "=== 各 serial 节点下是否有 bluetooth/bt 子 ==="
for d in "$L"/soc/serial@* "$L"/soc/*uart*; do
	[ -d "$d" ] || continue
	b=$(basename "$d")
	sub=$(ls "$d" 2>/dev/null | grep -iE 'bluetooth|bt|hci' | head -3)
	echo "$b : subs=[$sub]"
done 2>/dev/null | head -20
echo
echo "=== 主线 uart20 节点详情 ==="
grep -n -A14 'uart20: serial@894000' /mnt/f/thor/work/kernels/linux-6.14/arch/arm64/boot/dts/qcom/sm8450.dtsi | head -18