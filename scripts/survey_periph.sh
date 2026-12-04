#!/bin/bash
# survey_periph.sh: 普查 vendor live DT 里的外设节点，标出哪些依赖 TLMM（gpio）
L=/tmp/livedt
echo "=== 总线/外设节点 ==="
for pat in "charger" "battery" "batt" "gauge" "fuel" "wlan" "wifi" "cnss" "bt" "nfc" "spmi" "i2c@" "spi@" "pcie" "usb" "typec" "pd" "haptics" "vibrat" "cam" "flash" "led"; do
	n=$(find "$L/soc" -maxdepth 1 -type d -name "*${pat}*" 2>/dev/null | wc -l)
	if [ "$n" -gt 0 ]; then
		echo "--- $pat ($n) ---"
		find "$L/soc" -maxdepth 1 -type d -name "*${pat}*" 2>/dev/null | head -6
	fi
done

echo
echo "=== SPMI / I2C 总线上的子节点 ==="
find "$L/soc" -maxdepth 3 -type d \( -name "*spmi*" -o -name "*i2c*" \) 2>/dev/null | head -20