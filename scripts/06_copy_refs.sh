#!/bin/bash
# 把主线参考文件拷到工作区（Windows 侧可读），便于写 DTS 时对照
set -o pipefail
SRC=/home/builder/thor-mainline/linux
DST=/mnt/f/thor/work/dts-mainline/ref
mkdir -p "$DST"
cp -f "$SRC/arch/arm64/boot/dts/qcom/sm8475.dtsi" "$DST/"
cp -f "$SRC/arch/arm64/boot/dts/qcom/sm8450.dtsi" "$DST/"
cp -f "$SRC/arch/arm64/boot/dts/qcom/sm8475-xiaomi-diting.dts" "$DST/"
cp -f "$SRC/arch/arm64/boot/dts/qcom/sm8475-nothing-pong.dts" "$DST/"
cp -f "$SRC/arch/arm64/boot/dts/qcom/sm8450-xiaomi-cupid.dts" "$DST/"
cp -f "$SRC/arch/arm64/boot/dts/qcom/Makefile" "$DST/qcom-Makefile"
cp -f "$SRC/Documentation/devicetree/bindings/arm/qcom.yaml" "$DST/qcom.yaml"
cp -f "$SRC/arch/arm64/boot/dts/qcom/pm8350.dtsi" "$DST/"
cp -f "$SRC/arch/arm64/boot/dts/qcom/pm8350b.dtsi" "$DST/"
cp -f "$SRC/arch/arm64/boot/dts/qcom/pm8350c.dtsi" "$DST/"
cp -f "$SRC/arch/arm64/boot/dts/qcom/pm8450.dtsi" "$DST/"
cp -f "$SRC/arch/arm64/boot/dts/qcom/pmk8350.dtsi" "$DST/"
cp -f "$SRC/arch/arm64/boot/dts/qcom/pmr735a.dtsi" "$DST/"
ls -la "$DST"
echo "--- sm8475 patchset (git absent, list files) ---"
ls "$SRC/arch/arm64/boot/dts/qcom/" | head -5
echo "--- kernel version ---"
head -5 "$SRC/Makefile"