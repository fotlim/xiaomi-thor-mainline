#!/bin/bash
set -e
K=/home/builder/thor-mainline/linux
O=/mnt/f/thor/work/dts-mainline/out

echo "=== 两份 DTS 是否一致 ==="
if diff -q "$K/arch/arm64/boot/dts/qcom/sm8475-xiaomi-thor.dts" "$O/sm8475-xiaomi-thor.dts" >/dev/null; then
  echo "identical"
else
  echo "DIFFER (逐行差异如下)"
  diff "$K/arch/arm64/boot/dts/qcom/sm8475-xiaomi-thor.dts" "$O/sm8475-xiaomi-thor.dts" | head -40
fi