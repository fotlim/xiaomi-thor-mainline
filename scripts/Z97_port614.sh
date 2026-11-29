#!/bin/bash
# Z97: port the DTS from the linux-next tree into linux-6.14 and test-compile
# just the DTB.  Fast way to find out whether 6.14's sm8450.dtsi still provides
# every label sm8475.dtsi references.
set -e
K614=/mnt/f/thor/work/kernels/linux-6.14
KNEXT=/home/builder/thor-mainline/linux
OUT=/mnt/f/thor/work/dts-mainline/out
Q=$K614/arch/arm64/boot/dts/qcom

echo "=== copy dts files ==="
cp -f "$KNEXT/arch/arm64/boot/dts/qcom/sm8475.dtsi" "$Q/"
cp -f "$OUT/sm8475-xiaomi-thor.dts" "$Q/"
ls -l "$Q/sm8475.dtsi" "$Q/sm8475-xiaomi-thor.dts"

echo "=== cpp ==="
cd "$K614"
cpp -nostdinc \
	-I "$K614/include" \
	-I "$Q" \
	-I "$K614/arch/arm64/boot/dts" \
	-undef -D__DTS__ -x assembler-with-cpp \
	-o /tmp/thor614.dts "$Q/sm8475-xiaomi-thor.dts" 2>&1 | head -30

echo "=== dtc ==="
dtc -q -I dts -O dtb -o "$OUT/sm8475-xiaomi-thor-614.dtb" /tmp/thor614.dts 2>&1 | head -30
ls -l "$OUT/sm8475-xiaomi-thor-614.dtb"