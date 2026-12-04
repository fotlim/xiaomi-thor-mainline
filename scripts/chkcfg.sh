#!/bin/bash
# chkcfg.sh: 检查若干配置项
C=/var/tmp/kbuild/.config
for s in QCOM_TSENS QCOM_SPMI_ADC5 QCOM_SPMI_TEMP_ALARM THERMAL THERMAL_OF \
	QCOM_RPMH QCOM_SMD_RPM QCOM_RPMHPD QCOM_RPMPD REGULATOR_QCOM_RPMH \
	RTC_DRV_PM8XXX I2C_QCOM_GENI SPI_QCOM_GENI MFD_QCOM_SPMI_PMIC \
	INPUT_EVDEV LEDS_CLASS HWMON; do
	line=$(grep -E "^CONFIG_${s}=" "$C" 2>/dev/null)
	if [ -z "$line" ]; then line="MISSING"; fi
	printf '%-30s %s\n' "$s" "$line"
done