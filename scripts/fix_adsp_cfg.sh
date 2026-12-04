#!/bin/bash
# fix_adsp_cfg.sh: 按依赖顺序把 ADSP/PAS/pmic_glink 相关全部设为内建，并验证
K=/var/tmp/kbuild
cd "$K" || exit 1
export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-

EN="QCOM_SCM QCOM_PIL_INFO QCOM_MDT_LOADER QCOM_RPROC_COMMON QCOM_Q6V5_COMMON \
QCOM_Q6V5_PAS QCOM_QMI_HELPERS RPMSG RPMSG_QCOM_GLINK \
RPMSG_QCOM_GLINK_SMEM QCOM_PMIC_GLINK RPMSG_CHAR QCOM_SMEM"

for pass in 1 2 3; do
	make olddefconfig >/dev/null 2>&1
	for s in $EN; do
		./scripts/config --enable "$s" >/dev/null 2>&1
	done
done
make olddefconfig >/dev/null 2>&1

echo "=== 验证 ==="
for s in QCOM_SCM QCOM_PIL_INFO QCOM_MDT_LOADER QCOM_RPROC_COMMON QCOM_Q6V5_PAS \
	QCOM_QMI_HELPERS RPMSG_QCOM_GLINK_SMEM QCOM_PMIC_GLINK; do
	line=$(grep -E "^CONFIG_${s}=" .config)
	if [ -z "$line" ]; then line="MISSING"; fi
	printf '%-28s %s\n' "$s" "$line"
done