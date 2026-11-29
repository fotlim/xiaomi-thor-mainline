#!/bin/bash
K=/home/builder/thor-mainline/linux
echo "=== qcom Makefile 里的 sm8475 条目 ==="
grep -n "sm8475" "$K/arch/arm64/boot/dts/qcom/Makefile"
echo
echo "=== 树里实际存在的 sm8475*.dts ==="
ls -l "$K"/arch/arm64/boot/dts/qcom/sm8475*.dts 2>/dev/null
echo
echo "=== diting dts 里 include 了什么 / 有什么特有节点 ==="
if [ -f "$K/arch/arm64/boot/dts/qcom/sm8475-xiaomi-diting.dts" ]; then
  head -40 "$K/arch/arm64/boot/dts/qcom/sm8475-xiaomi-diting.dts"
fi
echo
echo "=== 已构建出来的 dtb ==="
ls -l "$K/build/arch/arm64/boot/dts/qcom/"sm8475*.dtb 2>/dev/null