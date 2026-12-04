#!/bin/bash
# audio_recon.sh: 音频相关侦察
K=/mnt/f/thor/work/kernels/linux-6.14
C=/var/tmp/kbuild/.config

echo "=== 主线 qcom 音频机器驱动（sm8xxx 等）==="
ls "$K/sound/soc/qcom/" | grep -E 'sm8|sm9|sc8|x1e' | head -12

echo
echo "=== 配置项 ==="
for s in SND_SOC_QDSP6 SND_SOC_QDSP6_APM SND_SOC_QDSP6_PRM SND_SOC_QDSP6_ASM \
	SND_SOC_QDSP6_COMMON SND_SOC_WSA883X SND_SOC_LPASS_WSA_MACRO \
	SND_SOC_LPASS_RX_MACRO SND_SOC_LPASS_TX_MACRO SND_SOC_LPASS_VA_MACRO \
	SND_SOC_QCOM_SDW SOUNDWIRE SND_SOC_SIMPLE_AMPLIFIER; do
	line=$(grep -E "^CONFIG_${s}=" "$C" 2>/dev/null)
	if [ -z "$line" ]; then line="MISSING"; fi
	printf '%-32s %s\n' "$s" "$line"
done

echo
echo "=== DT 里 lpass 宏/电源 ===\n"
grep -nE 'lpass-wsa-macro|lpass-va-macro|lpass-rx-macro|lpass-tx-macro|wsa883|sound' \
	"$K/arch/arm64/boot/dts/qcom/sm8450.dtsi" | head -16