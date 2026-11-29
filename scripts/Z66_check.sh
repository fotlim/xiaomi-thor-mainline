#!/bin/bash
# 校验当前 DTS 交付物：编译 + dtbs_check
set -o pipefail
export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-
K=/home/builder/thor-mainline/linux
O=/mnt/f/thor/work/dts-mainline/out

cp -f "$O/sm8475-xiaomi-thor.dts" "$K/arch/arm64/boot/dts/qcom/sm8475-xiaomi-thor.dts"
cd "$K" || exit 1

echo "=== 编译 dtb ==="
make O=build qcom/sm8475-xiaomi-thor.dtb 2>&1 | tail -3
cp -f build/arch/arm64/boot/dts/qcom/sm8475-xiaomi-thor.dtb "$O/thor-final.dtb"

echo
echo "=== dtbs_check ==="
make O=build CHECK_DTBS=1 qcom/sm8475-xiaomi-thor.dtb 2>&1 | tee "$O/dtbs_check-final2.log" | tail -5
echo
echo "=== 警告/错误统计 ==="
grep -c 'Warning' "$O/dtbs_check-final2.log" 2>/dev/null || echo "0 warnings"
grep -c 'Error' "$O/dtbs_check-final2.log" 2>/dev/null || echo "0 errors"
echo
echo "=== DTS 统计 ==="
wc -l "$O/sm8475-xiaomi-thor.dts"
echo "=== 关键属性 ==="
dtc -q -I dtb -O dts "$O/thor-final.dtb" -o /tmp/fin2.dts
grep -c 'reset-gpios' /tmp/fin2.dts
grep -n -A3 'pm8350c_l9: ldo9' "$O/sm8475-xiaomi-thor.dts" | head -6