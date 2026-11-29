#!/bin/bash
# 检查本地测试 dtb 里的 /memory 和厂商属性
set -o pipefail
B=/home/builder/thor-mainline/linux/build/scripts/dtc/dtc
D=/mnt/f/thor/work/dts-mainline/out/local/thor-local.dtb
$B -I dtb -O dts "$D" > /tmp/local.dts 2> /tmp/local.err
echo "dtc exit=$?  lines=$(wc -l < /tmp/local.dts)"
echo "=== 根节点前 14 行 ==="
sed -n '1,14p' /tmp/local.dts
echo "=== memory 节点 ==="
grep -n -A6 '^\tmemory {' /tmp/local.dts | head -10
echo "=== device_type = memory 出现次数 ==="
grep -c 'device_type = "memory"' /tmp/local.dts
echo "=== msm-id / board-id ==="
grep -nE 'qcom,msm-id|qcom,board-id' /tmp/local.dts