#!/bin/bash
# adsp_recon.sh: 侦察 ADSP remoteproc 所需的主线侧条件
K=/mnt/f/thor/work/kernels/linux-6.14
C=/var/tmp/kbuild/.config

echo "=== sm8450.dtsi 里的 adsp 节点 ==="
grep -n -A28 'remoteproc_adsp\|adsp-pas\|adsp@' "$K/arch/arm64/boot/dts/qcom/sm8450.dtsi" | head -40

echo
echo "=== 相关配置项 ==="
for s in QCOM_Q6V5_ADSP QCOM_Q6V5_PAS QCOM_Q6V5 QCOM_RPROC_COMMON QCOM_QMI_HELPERS \
	QCOM_SMEM QCOM_SMD_RPM QCOM_GLINK_RPM QCOM_GLINK_SMEM QCOM_SMEM_STATE \
	QCOM_APCS_IPC REMOTEPROC RPMSG_CHAR QCOM_RPMSG_CHAR QCOM_PMIC_GLINK \
	QCOM_QMI_HELPERS; do
	line=$(grep -E "^CONFIG_${s}=" "$C" 2>/dev/null)
	if [ -z "$line" ]; then line="MISSING"; fi
	printf '%-28s %s\n' "$s" "$line"
done

echo
echo "=== 驱动文件 ==="
ls "$K/drivers/remoteproc/qcom_q6v5_adsp.c" 2>/dev/null
ls "$K/drivers/soc/qcom/pmic_glink.c" 2>/dev/null
ls "$K/drivers/power/supply/qcom_battmgr.c" 2>/dev/null