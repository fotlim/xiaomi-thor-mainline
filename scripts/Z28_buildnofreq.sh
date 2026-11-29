#!/bin/bash
# 用当前 out DTS（含 ldo9 网格修正 + 删除 freq-table-hz）重编 DTB
set -o pipefail
export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-
K=/home/builder/thor-mainline/linux
O=/mnt/f/thor/work/dts-mainline/out
D=$K/arch/arm64/boot/dts/qcom/sm8475-xiaomi-thor.dts

cp -f "$O/sm8475-xiaomi-thor.dts" "$D"
cd "$K" || exit 1
make O=build qcom/sm8475-xiaomi-thor.dtb 2>&1 | tail -4
cp -f build/arch/arm64/boot/dts/qcom/sm8475-xiaomi-thor.dtb "$O/thor-nofreq.dtb"
ls -l "$O/thor-nofreq.dtb"
python3 /mnt/f/thor/work/dts-mainline/scripts/Z10_dtbcheck.py "$O/thor-nofreq.dtb"
echo "=== 确认 freq-table-hz 已消失 ==="
dtc -q -I dtb -O dts "$O/thor-nofreq.dtb" -o /tmp/nofreq.dts && \
  (grep -c 'freq-table-hz' /tmp/nofreq.dts || true)
grep -n -A3 'ufshc@1d84000' /tmp/nofreq.dts | head -8