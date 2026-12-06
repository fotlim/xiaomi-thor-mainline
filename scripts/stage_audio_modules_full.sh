#!/bin/bash
# Collect QDSP6 + sound-card modules into out/audio-modules-full for initramfs.
set -euo pipefail
repo=$(cd "$(dirname "$0")/.." && pwd)
K=/var/tmp/kbuild
out="$repo/out/audio-modules-full"
rm -rf "$out"
mkdir -p "$out"
cp -a "$repo"/out/audio-modules/*.ko "$out/"
for m in \
	drivers/firmware/cirrus/cs_dsp.ko \
	sound/soc/codecs/snd-soc-wm-adsp.ko \
	sound/soc/codecs/snd-soc-cs35l41-lib.ko \
	sound/soc/codecs/snd-soc-cs35l41.ko \
	sound/soc/codecs/snd-soc-cs35l41-i2c.ko \
	drivers/soundwire/soundwire-bus.ko \
	drivers/base/regmap/regmap-sdw.ko \
	drivers/slimbus/slimbus.ko \
	drivers/soundwire/soundwire-qcom.ko \
	drivers/pinctrl/qcom/pinctrl-lpass-lpi.ko \
	drivers/pinctrl/qcom/pinctrl-sm8450-lpass-lpi.ko \
	sound/soc/codecs/snd-soc-wcd-classh.ko \
	sound/soc/codecs/snd-soc-wcd-mbhc.ko \
	sound/soc/codecs/snd-soc-wcd938x.ko \
	sound/soc/codecs/snd-soc-wcd938x-sdw.ko \
	sound/soc/codecs/snd-soc-lpass-macro-common.ko \
	sound/soc/codecs/snd-soc-lpass-rx-macro.ko \
	sound/soc/codecs/snd-soc-lpass-tx-macro.ko \
	sound/soc/codecs/snd-soc-lpass-va-macro.ko \
	sound/soc/qcom/snd-soc-qcom-common.ko \
	sound/soc/qcom/snd-soc-qcom-sdw.ko \
	sound/soc/qcom/snd-soc-sc8280xp.ko; do
	cp -a "$K/$m" "$out/"
done
cp "$repo/out/audio-modules/order" "$out/order"
cat >> "$out/order" <<'EOF'
cs_dsp.ko
snd-soc-wm-adsp.ko
snd-soc-cs35l41-lib.ko
snd-soc-cs35l41.ko
snd-soc-cs35l41-i2c.ko
soundwire-bus.ko
regmap-sdw.ko
slimbus.ko
pinctrl-lpass-lpi.ko
pinctrl-sm8450-lpass-lpi.ko
soundwire-qcom.ko
snd-soc-wcd-classh.ko
snd-soc-wcd-mbhc.ko
snd-soc-wcd938x-sdw.ko
snd-soc-wcd938x.ko
snd-soc-lpass-macro-common.ko
snd-soc-lpass-rx-macro.ko
snd-soc-lpass-tx-macro.ko
snd-soc-lpass-va-macro.ko
snd-soc-qcom-common.ko
snd-soc-qcom-sdw.ko
snd-soc-sc8280xp.ko
EOF
ls -l "$out" | tail -30
du -sh "$out"
