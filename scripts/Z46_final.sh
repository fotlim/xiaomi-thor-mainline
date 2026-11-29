#!/bin/bash
# 用当前 DTS（已含所有修正）重编 DTB，并打「富信息版」探针
set -o pipefail
export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
K=/home/builder/thor-mainline/linux
export BOOTARGS='console=tty0 loglevel=7 panic=10 iomem=relaxed'

echo "=== 用 DTS 重编 DTB ==="
cp -f "$O/sm8475-xiaomi-thor.dts" "$K/arch/arm64/boot/dts/qcom/sm8475-xiaomi-thor.dts"
cd "$K" || exit 1
make O=build qcom/sm8475-xiaomi-thor.dtb 2>&1 | tail -3
cp -f build/arch/arm64/boot/dts/qcom/sm8475-xiaomi-thor.dtb "$O/thor-final.dtb"
ls -l "$O/thor-final.dtb"

echo "=== 关键属性确认 ==="
dtc -q -I dtb -O dts "$O/thor-final.dtb" -o /tmp/f.dts
echo -n "reset-gpios 出现次数: "; grep -c 'reset-gpios' /tmp/f.dts || true
echo -n "freq-table-hz 出现次数: "; grep -c 'freq-table-hz' /tmp/f.dts || true
grep -n -A5 'ramoops@a7000000' /tmp/f.dts | head -8
grep -n -A2 'pinctrl@f100000 {' /tmp/f.dts | head -3

echo "=== 打富信息版探针 ==="
bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-step" "$S/init_p44.c" 1800 \
  "$O/thor-final.dtb" "$O/boot/thor-ufsok.img" 7 2>&1 | tail -2
ls -l "$O/boot/thor-ufsok.img"