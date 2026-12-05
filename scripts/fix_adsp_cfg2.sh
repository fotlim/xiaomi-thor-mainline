#!/bin/bash
# fix_adsp_cfg2.sh: 先看挡路的符号，再按序设内建并验证
K=/var/tmp/kbuild
cd "$K" || exit 1
export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-

echo "=== 当前挡路的符号 ==="
for s in QCOM_AOSS_QMP RPMSG_QCOM_GLINK QCOM_SYSMON QCOM_SMEM RPMSG_QCOM_SMD; do
	line=$(grep -E "^CONFIG_${s}=" .config)
	if [ -z "$line" ]; then line="(unset)"; fi
	printf '%-24s %s\n' "$s" "$line"
done

echo
echo "=== 设为内建 ==="
for s in QCOM_APR SND_SOC SND_SOC_QCOM SND_SOC_QDSP6 SND_SOC_QDSP6_COMMON SND_SOC_QDSP6_APM SND_SOC_QDSP6_ASM SND_SOC_QDSP6_PRM SND_SOC_LPASS_WSA_MACRO SND_SOC_LPASS_RX_MACRO SND_SOC_LPASS_TX_MACRO SND_SOC_LPASS_VA_MACRO SND_SOC_WSA883X SOUNDWIRE SND_SOC_QCOM_SDW PHY_QCOM_QMP_PCIE PHY_QCOM_QMP_PCIE_8996 PHY_QCOM_QMP_PCIE_SA8775P PHY_QCOM_QMP_PCIE_SC8280XP CFG80211 MAC80211 RFKILL ATH_COMMON ATH11K ATH11K_PCI ATH11K_AHB PCIE_QCOM PCIE_DW PCIE_DW_HOST BATTERY_QCOM_BATTMGR TYPEC_UCSI QRTR QRTR_SMD QRTR_TUN TYPEC QCOM_SYSMON QCOM_AOSS_QMP RPMSG_QCOM_GLINK RPMSG_QCOM_GLINK_SMEM QCOM_QMI_HELPERS QCOM_FASTRPC \
	QCOM_PMIC_GLINK QCOM_Q6V5_PAS QCOM_Q6V5_ADSP; do
	sed -i "s/^CONFIG_${s}=.*/CONFIG_${s}=y/" .config 2>/dev/null
	if ! grep -q "^CONFIG_${s}=" .config; then echo "CONFIG_${s}=y" >> .config; fi
done
make olddefconfig >/dev/null 2>&1

echo "=== 验证 ==="
for s in QCOM_AOSS_QMP RPMSG_QCOM_GLINK QCOM_QMI_HELPERS QCOM_PMIC_GLINK \
	QCOM_Q6V5_PAS QCOM_RPROC_COMMON QCOM_Q6V5_COMMON QCOM_PIL_INFO; do
	line=$(grep -E "^CONFIG_${s}=" .config)
	if [ -z "$line" ]; then line="MISSING"; fi
	printf '%-28s %s\n' "$s" "$line"
done