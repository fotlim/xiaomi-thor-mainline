#!/bin/bash
set -o pipefail
export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-
K=/home/builder/thor-mainline/linux
O=/mnt/f/thor/work/dts-mainline/out

cd "$K" || exit 1

# 备份并打补丁（只打一次）
F=drivers/ufs/core/ufshcd.c
[ -f "$F.orig-thor" ] || cp -f "$F" "$F.orig-thor"
cp -f "$F.orig-thor" "$F"
python3 /mnt/f/thor/work/dts-mainline/scripts/Z29_patchufshcd.py "$F" || exit 1

echo "=== 恢复 DTS 里的 freq-table-hz ==="
python3 /mnt/f/thor/work/dts-mainline/scripts/Z14_stripvolt.py /dev/null /dev/null 2>/dev/null || true
# 直接用带 freq-table-hz 的版本：从 .orig 出发 + ldo9 修正
cp -f "$O/sm8475-xiaomi-thor.dts.orig" "$O/sm8475-xiaomi-thor.dts"
python3 - "$O/sm8475-xiaomi-thor.dts" <<'PY'
import sys
p = sys.argv[1]
lines = open(p).read().split('\n')
start = None
for i, l in enumerate(lines):
    if 'pm8350c_l9: ldo9 {' in l:
        start = i
        break
assert start is not None, '找不到 pm8350c_l9'
n = 0
for i in range(start, min(start + 8, len(lines))):
    if '3300000' in lines[i]:
        lines[i] = lines[i].replace('3300000', '3304000')
        n += 1
open(p, 'w').write('\n'.join(lines))
print(f'ldo9 改了 {n} 行')
PY

echo "=== 编译内核 + DTB ==="
make O=build -j"$(nproc)" Image 2>&1 | tail -3
cp -f build/arch/arm64/boot/Image "$O/boot/Image-thor-ufsfix"

cp -f "$O/sm8475-xiaomi-thor.dts" "$K/arch/arm64/boot/dts/qcom/sm8475-xiaomi-thor.dts"
make O=build qcom/sm8475-xiaomi-thor.dtb 2>&1 | tail -3
cp -f build/arch/arm64/boot/dts/qcom/sm8475-xiaomi-thor.dtb "$O/thor-ufsfix.dtb"
ls -l "$O/boot/Image-thor-ufsfix" "$O/thor-ufsfix.dtb"
echo "=== DTB 里 freq-table-hz 是否回来了 ==="
dtc -q -I dtb -O dts "$O/thor-ufsfix.dtb" -o /tmp/ufsfix.dts && grep -c 'freq-table-hz' /tmp/ufsfix.dts