#!/bin/bash
C=/home/builder/thor-mainline/linux/build/.config
echo "=== 稳压器 / SPMI / RPMh / PMIC 驱动 ==="
for k in REGULATOR REGULATOR_RPMH QCOM_RPMH QCOM_RPMHPD QCOM_SPMI QCOM_SPMI_RPMH SPMI SPMI_MSM_PMIC_ARB QCOM_SCM QCOM_SMD_RPM QCOM_LLCC I2C_QCOM_GENI PINCTRL_QCOM PINCTRL_MSM MFD_SPMI_PMIC QCOM_PMIC_GPIO COMMON_CLK_QCOM QCOM_CLK_RPMH QCOM_CLK_RPM; do
  a=$(grep -E "^CONFIG_${k}=" "$C" | head -1)
  b=$(grep -E "^# CONFIG_${k} is not set" "$C" | head -1)
  if [ -n "$a" ]; then echo "  $a"; elif [ -n "$b" ]; then echo "  $b"; else echo "  (缺失) $k"; fi
done
echo
echo "=== 与 UFS 直接相关 ==="
for k in SCSI_UFS_QCOM PHY_QCOM_QMP_UFS PHY_QCOM_QMP RESET_QCOM PINCTRL_QCOM UFS_QCOM; do
  a=$(grep -E "^CONFIG_${k}=" "$C" | head -1)
  b=$(grep -E "^# CONFIG_${k} is not set" "$C" | head -1)
  if [ -n "$a" ]; then echo "  $a"; elif [ -n "$b" ]; then echo "  $b"; else echo "  (缺失) $k"; fi
done