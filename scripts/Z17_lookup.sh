#!/bin/bash
cd /home/builder/thor-mainline/linux || exit 1

echo "=== sm8450-hdk.dts 里的 ufs / phy 配置 ==="
grep -n -B2 -A18 'ufs_mem_phy\|ufs_mem_hc' arch/arm64/boot/dts/qcom/sm8450-hdk.dts | head -70
echo
echo "=== hdk 的 pm8350c ldo10 / ldo9 ==="
grep -n -A6 'ldo9 {\|ldo10 {' arch/arm64/boot/dts/qcom/sm8450-hdk.dts | head -40