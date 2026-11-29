#!/bin/bash
# 证据：qcom,freq-domain 的报错在本树每块骁龙板子上都有（平台既有问题，非 thor 引入）
set -o pipefail
K=/home/builder/thor-mainline/linux
cd "$K" || exit 1
export ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu-
export PATH=/home/builder/.local/bin:$PATH
L=/mnt/f/thor/work/dts-mainline/out/freqdomain-evidence.log
: > "$L"
for b in sm8450-hdk sm8475-nothing-pong sm8475-xiaomi-diting sm8475-xiaomi-thor ; do
  echo "### $b" >> "$L"
  rm -f build/arch/arm64/boot/dts/qcom/"$b".dtb
  make O=build -j"$(nproc)" CHECK_DTBS=1 "qcom/$b.dtb" >> "$L" 2>&1
done
echo "板子                          freq-domain | 其他" 
for b in sm8450-hdk sm8475-nothing-pong sm8475-xiaomi-diting sm8475-xiaomi-thor ; do
  blk=$(awk "/### $b/{f=1;next} /### /{f=0} f" "$L")
  n=$(printf '%s\n' "$blk" | grep -c 'freq-domain')
  o=$(printf '%s\n' "$blk" | grep 'dtb:' | grep -vc 'freq-domain')
  printf "%-28s %-13s %s\n" "$b" "$n" "$o"
done