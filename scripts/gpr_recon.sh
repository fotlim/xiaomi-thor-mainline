#!/bin/bash
# gpr_recon.sh: 查 GPR / q6apm / q6prm 的驱动与配置
K=/mnt/f/thor/work/kernels/linux-6.14
cd "$K" || exit 1

echo "=== 找 'qcom,gpr' 的驱动 ==="
grep -rn 'qcom,gpr' --include=*.c sound drivers | head -5

echo
echo "=== qdsp6 目录（apm/prm/gpr）==="
ls sound/soc/qcom/qdsp6/ | grep -iE 'gpr|apm|prm|common|Kconfig|Makefile'

echo
echo "=== Kconfig 里 GPR/APM/PRM 条目 ==="
grep -n -A6 'config SND_SOC_QDSP6_APM$\|config SND_SOC_QDSP6_PRM$\|config SND_SOC_QDSP6_COMMON$' sound/soc/qcom/qdsp6/Kconfig 2>/dev/null | head -30
ls sound/soc/qcom/qdsp6/Kconfig 2>/dev/null || find sound -name Kconfig | head -5

echo
echo "=== 当前配置 ==="
C=/var/tmp/kbuild/.config
for s in SND_SOC_QDSP6_APM SND_SOC_QDSP6_PRM SND_SOC_QDSP6_COMMON SND_SOC_QDSP6_APM_DAI \
	SND_SOC_QDSP6_APM_LPASS_DAI QCOM_GPR SND_SOC_GPR; do
	line=$(grep -E "^CONFIG_${s}=" "$C" 2>/dev/null)
	[ -z "$line" ] && line="MISSING"
	printf '%-32s %s\n' "$s" "$line"
done