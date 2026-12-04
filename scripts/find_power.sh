#!/bin/bash
# find_power.sh: 找充电/电池/电量计节点
L=/tmp/livedt
echo "=== 含 chgr / charger / batt / fg / gauge / bq 的节点 ==="
find "$L" -type d \( -iname "*chgr*" -o -iname "*charger*" -o -iname "*batt*" -o -iname "*bq*" -o -iname "*fg@*" -o -iname "*gauge*" -o -iname "*sc858*" -o -iname "*cp*" \) 2>/dev/null | grep -vE 'tpdm|hwmon|cpu' | head -25

echo
echo "=== cnss / wifi 节点属性 ==="
C="$L/soc/qcom,cnss-qca6490@b0000000"
for f in compatible reg status qcom,wlan-cb-force; do
	if [ -f "$C/$f" ]; then echo -n "$f = 0x"; xxd -p "$C/$f" | tr -d '\n'; echo; fi
done
ls "$C" 2>/dev/null | head -30

echo
echo "=== pcie 节点 ==="
for p in "$L/soc/qcom,pcie@1c08000" "$L/soc/qcom,pcie@1c00000"; do
	echo "--- $p ---"
	for f in compatible reg status; do
		if [ -f "$p/$f" ]; then echo -n "  $f = 0x"; xxd -p "$p/$f" | tr -d '\n'; echo; fi
	done
done