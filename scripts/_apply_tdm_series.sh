#!/bin/bash
set -e
cd /var/tmp/kbuild
mkdir -p /tmp/tdm-src-backup
for f in \
	include/uapi/sound/snd_ar_tokens.h \
	sound/soc/qcom/qdsp6/audioreach.c \
	sound/soc/qcom/qdsp6/audioreach.h \
	sound/soc/qcom/qdsp6/topology.c \
	sound/soc/qcom/qdsp6/q6apm-lpass-dais.c \
	include/dt-bindings/sound/qcom,q6dsp-lpass-ports.h \
	sound/soc/qcom/qdsp6/q6prm-clocks.c \
	sound/soc/qcom/qdsp6/q6prm.h \
	sound/soc/qcom/common.c \
	sound/soc/qcom/common.h \
	sound/soc/qcom/sc8280xp.c; do
	mkdir -p "/tmp/tdm-src-backup/$(dirname "$f")"
	cp -a "$f" "/tmp/tdm-src-backup/$f"
done
for p in /mnt/f/thor/work/dts-mainline/patches/audioreach-tdm-v4/*.patch; do
	echo "=== apply $p ==="
	patch -p1 --forward --batch < "$p" 2>&1 | tail -12 || true
done
echo === REJECTS ===
find . -name '*.rej' -print
