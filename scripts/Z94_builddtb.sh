#!/bin/bash
# Z94: install our DTS into the kernel tree and compile just that DTB.
set -e
K=/home/builder/thor-mainline/linux
O=/mnt/f/thor/work/dts-mainline/out
cd "$K" || exit 1

if [ ! -f /tmp/thor-dts-backup.dts ]; then
	cp -f arch/arm64/boot/dts/qcom/sm8475-xiaomi-thor.dts /tmp/thor-dts-backup.dts
	echo "backed up original dts to /tmp/thor-dts-backup.dts"
fi

cp -f "$O/sm8475-xiaomi-thor.dts" arch/arm64/boot/dts/qcom/sm8475-xiaomi-thor.dts

export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-
make O=build -j"$(nproc)" arch/arm64/boot/dts/qcom/sm8475-xiaomi-thor.dtb 2>&1 | tail -10

D=build/arch/arm64/boot/dts/qcom/sm8475-xiaomi-thor.dtb
ls -l "$D"
cp -f "$D" "$O/sm8475-xiaomi-thor-fresh.dtb"
echo "copied to $O/sm8475-xiaomi-thor-fresh.dtb"