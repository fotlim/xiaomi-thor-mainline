#!/bin/bash
# 补上 PMIC 供电/GPIO 相关驱动（REGULATOR_RPMH 是关键），重编内核
set -o pipefail
export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-
K=/home/builder/thor-mainline/linux
O=/mnt/f/thor/work/dts-mainline/out
CFG="$K/build/.config"
cd "$K" || exit 1
S=scripts/config

echo "=== 打开稳压器 / PMIC GPIO / 相关 ==="
"$S" --file "$CFG" --enable REGULATOR
"$S" --file "$CFG" --enable REGULATOR_RPMH
"$S" --file "$CFG" --enable QCOM_PMIC_GPIO
"$S" --file "$CFG" --enable QCOM_SPMI_ADC5 2>/dev/null
"$S" --file "$CFG" --enable NVMEM_RPMH 2>/dev/null
"$S" --file "$CFG" --enable PINCTRL_MSM
"$S" --file "$CFG" --enable PINCTRL_SPMI_MISC 2>/dev/null
make O=build olddefconfig 2>&1 | tail -2

echo "=== 确认 ==="
for k in REGULATOR_RPMH QCOM_PMIC_GPIO QCOM_RPMH SPMI_MSM_PMIC_ARB MFD_SPMI_PMIC SCSI_UFS_QCOM PHY_QCOM_QMP_UFS; do
  a=$(grep -E "^CONFIG_${k}=" "$CFG" | head -1)
  b=$(grep -E "^# CONFIG_${k} is not set" "$CFG" | head -1)
  echo "  ${a:-${b:-（缺失）}}"
done

echo "=== 编译 ==="
make O=build -j"$(nproc)" Image 2>&1 | tail -4
cp -f build/arch/arm64/boot/Image "$O/boot/Image-thor-pmic"
ls -l "$O/boot/Image-thor-pmic"