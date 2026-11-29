#!/bin/bash
C=/home/builder/thor-mainline/linux/build/.config
echo "=== RPMh / RSC / PDC / SPMI 通信链 ==="
for k in QCOM_RPMH QCOM_RPMHPD QCOM_RSC_... QCOM_PDC QCOM_SPMI QCOM_SPMI_RPMH SPMI_MSM_PMIC_ARB MFD_SPMI_PMIC REGULATOR_QCOM_RPMH INTERCONNECT_QCOM_RPMH INTERCONNECT_QCOM ICC QCOM_ICC_BWMON QCOM_LLCC QCOM_GSBI QCOM_TSENS IRQ_QCOM_PDC ARM_SMMU; do
  a=$(grep -E "^CONFIG_${k}=" "$C" | head -1)
  b=$(grep -E "^# CONFIG_${k} is not set" "$C" | head -1)
  if [ -n "$a" ]; then echo "  $a"; elif [ -n "$b" ]; then echo "  $b"; else echo "  (缺失) $k"; fi
done
echo
echo "=== 树里 PDC 的 Kconfig 符号名 ==="
grep -rn "config .*PDC" /home/builder/thor-mainline/linux/drivers/irqchip/Kconfig | head -5
echo
echo "=== sm8450.dtsi 里 apps_rsc 节点引用 ==="
grep -n -A12 "apps_rsc" /home/builder/thor-mainline/linux/arch/arm64/boot/dts/qcom/sm8450.dtsi | head -30