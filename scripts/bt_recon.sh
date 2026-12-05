#!/bin/bash
K=/mnt/f/thor/work/kernels/linux-6.14
C=/var/tmp/kbuild/.config
echo "=== vendor BT 节点 (bt_qca6490) ==="
D=/tmp/livedt/soc/bt_qca6490
if [ -d "$D" ]; then
	ls "$D"
	echo "--- 属性 ---"
	for f in "$D"/*; do
		[ -f "$f" ] && { echo -n "$(basename $f) = 0x"; xxd -p "$f" | tr -d '\n' | head -c 120; echo; }
	done
fi
echo
echo "=== 主线 sm8450.dtsi bluetooth/uart ==="
grep -nE 'bluetooth|bt_qca|hci|uart' "$K/arch/arm64/boot/dts/qcom/sm8450.dtsi" | head -15
echo
echo "=== 配置 ==="
for s in BT BT_HCIUART BT_HCIUART_QCA BT_HCIUART_SERDEV SERIAL_MSM SERIAL_QCOM_GENI QCOM_GENI_SE; do
	line=$(grep -E "^CONFIG_${s}=" "$C" 2>/dev/null); [ -z "$line" ] && line="MISSING"
	printf '%-24s %s\n' "$s" "$line"
done