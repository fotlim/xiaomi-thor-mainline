#!/bin/bash
# 把 thor DTS 装进内核树、注册 dtb、编译（L0 验证）
set -o pipefail
K=/home/builder/thor-mainline/linux
SRC=/mnt/f/thor/work/dts-mainline/out/sm8475-xiaomi-thor.dts
cd "$K" || exit 1

cp -f "$SRC" arch/arm64/boot/dts/qcom/sm8475-xiaomi-thor.dts
if ! grep -q 'sm8475-xiaomi-thor.dtb' arch/arm64/boot/dts/qcom/Makefile; then
  sed -i '\|sm8475-xiaomi-diting.dtb|a dtb-$(CONFIG_ARCH_QCOM)\t+= sm8475-xiaomi-thor.dtb' \
    arch/arm64/boot/dts/qcom/Makefile
fi
echo "=== Makefile ==="
grep -n 'sm8475' arch/arm64/boot/dts/qcom/Makefile

export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-
echo "=== build ==="
make O=build -j"$(nproc)" qcom/sm8475-xiaomi-thor.dtb 2>&1 | tail -40
RC=${PIPESTATUS[0]}
echo "build exit=$RC"
ls -la build/arch/arm64/boot/dts/qcom/sm8475-xiaomi-thor.dtb 2>&1

echo "=== decompile round-trip ==="
build/scripts/dtc/dtc -I dtb -O dts build/arch/arm64/boot/dts/qcom/sm8475-xiaomi-thor.dtb \
    -o /mnt/f/thor/work/dts-mainline/out/thor-mine.dts 2>/mnt/f/thor/work/dts-mainline/out/thor-mine.err
echo "dtc exit=$?  size=$(stat -c%s /mnt/f/thor/work/dts-mainline/out/thor-mine.dts 2>/dev/null)"
grep -m2 -E 'model =|compatible = ' /mnt/f/thor/work/dts-mainline/out/thor-mine.dts
echo "=== dtc warnings (mine) ==="
wc -l < /mnt/f/thor/work/dts-mainline/out/thor-mine.err
head -20 /mnt/f/thor/work/dts-mainline/out/thor-mine.err