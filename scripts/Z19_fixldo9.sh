#!/bin/bash
# 只把 pm8350c ldo9 的 3300000 改成网格对齐的 3304000（按行处理，稳）
set -o pipefail
export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-
K=/home/builder/thor-mainline/linux
O=/mnt/f/thor/work/dts-mainline/out
D=$K/arch/arm64/boot/dts/qcom/sm8475-xiaomi-thor.dts

cp -f "$O/sm8475-xiaomi-thor.dts.orig" "$O/sm8475-xiaomi-thor.dts"

python3 - "$O/sm8475-xiaomi-thor.dts" <<'PY'
import sys
p = sys.argv[1]
lines = open(p).read().split('\n')
# 定位 pm8350c_l9 的 ldo9 块
start = None
for i, l in enumerate(lines):
    if 'pm8350c_l9: ldo9 {' in l:
        start = i
        break
if start is None:
    raise SystemExit('找不到 pm8350c_l9: ldo9')
n = 0
for i in range(start, min(start + 8, len(lines))):
    if '3300000' in lines[i]:
        lines[i] = lines[i].replace('3300000', '3304000')
        n += 1
open(p, 'w').write('\n'.join(lines))
print(f'changed {n} lines')
PY

grep -n -A5 'pm8350c_l9: ldo9 {' "$O/sm8475-xiaomi-thor.dts"

cp -f "$O/sm8475-xiaomi-thor.dts" "$D"
cd "$K" || exit 1
make O=build qcom/sm8475-xiaomi-thor.dtb 2>&1 | tail -3
cp -f build/arch/arm64/boot/dts/qcom/sm8475-xiaomi-thor.dtb "$O/thor-grid.dtb"
ls -l "$O/thor-grid.dtb"