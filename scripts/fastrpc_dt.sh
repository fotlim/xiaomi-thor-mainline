#!/bin/bash
K=/mnt/f/thor/work/kernels/linux-6.14
cd "$K" || exit 1
echo "=== sm8450.dtsi fastrpc 节点 status ==="
grep -n -A6 'fastrpc {' arch/arm64/boot/dts/qcom/sm8450.dtsi | head -12
echo
echo "=== fastrpc 配置 ==="
grep -E '^CONFIG_QCOM_FASTRPC=' /var/tmp/kbuild/.config
echo
echo "=== 交付 DTS 里有没有 fastrpc ==="
grep -n 'fastrpc' /mnt/f/thor/work/dts-mainline/out/sm8475-xiaomi-thor.dts | head -5