#!/bin/bash
# Build the QDSP6/APR modules needed to test whether the ADSP audio PD answers.
# The APR "PD bypass" patch is applied only for this build and restored
# afterwards, so the delivery tree keeps the upstream driver behaviour.
set -euo pipefail
repo=$(cd "$(dirname "$0")/.." && pwd)
K=/var/tmp/kbuild
out="$repo/out/audio-modules"
cd "$K"
export ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu-

if grep -q 'thor 本地补丁' drivers/soc/qcom/apr.c; then
	echo "apr.c already patched"
else
	cp drivers/soc/qcom/apr.c /tmp/apr.c.orig
	cp "$repo/patches/apr.c" drivers/soc/qcom/apr.c
fi

targets=(
	drivers/soc/qcom/apr.ko
	sound/soc/qcom/snd-soc-qcom-common.ko
	sound/soc/qcom/qdsp6/snd-q6dsp-common.ko
	sound/soc/qcom/qdsp6/q6core.ko
	sound/soc/qcom/qdsp6/snd-q6apm.ko
	sound/soc/qcom/qdsp6/q6apm-dai.ko
	sound/soc/qcom/qdsp6/q6apm-lpass-dais.ko
	sound/soc/qcom/qdsp6/q6prm.ko
	sound/soc/qcom/qdsp6/q6prm-clocks.ko
	sound/soc/qcom/qdsp6/q6afe.ko
	sound/soc/qcom/qdsp6/q6afe-dai.ko
	sound/soc/qcom/qdsp6/q6afe-clocks.ko
	sound/soc/qcom/qdsp6/q6adm.ko
	sound/soc/qcom/qdsp6/q6routing.ko
	sound/soc/qcom/qdsp6/q6asm.ko
	sound/soc/qcom/qdsp6/q6asm-dai.ko
)
make -j"$(nproc)" "${targets[@]}" >/tmp/audio-modules.log 2>&1 || {
	tail -60 /tmp/audio-modules.log
	[[ -f /tmp/apr.c.orig ]] && cp /tmp/apr.c.orig drivers/soc/qcom/apr.c
	exit 1
}

if [[ -f /tmp/apr.c.orig ]]; then
	cp /tmp/apr.c.orig drivers/soc/qcom/apr.c
	rm -f /tmp/apr.c.orig
fi

rm -rf "$out"
mkdir -p "$out"
for t in "${targets[@]}"; do
	cp -a "$t" "$out/$(basename "$t")"
done
cat > "$out/order" <<'EOF'
apr.ko
snd-soc-qcom-common.ko
snd-q6dsp-common.ko
q6core.ko
snd-q6apm.ko
q6apm-dai.ko
q6apm-lpass-dais.ko
q6prm.ko
q6prm-clocks.ko
q6afe.ko
q6afe-dai.ko
q6afe-clocks.ko
q6adm.ko
q6routing.ko
q6asm.ko
q6asm-dai.ko
EOF
ls -l "$out"
for m in "$out"/*.ko; do
	printf '%-32s %s\n' "$(basename "$m")" "$(modinfo -F depends "$m" 2>/dev/null)"
done
