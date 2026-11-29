#!/bin/bash
# ZBF: 把 thor-nomap.dtb 和 sm8475-xiaomi-thor-614b.dtb 的差异摊开
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
W=$(mktemp -d)
cd "$O" || exit 1
dtc -q -I dtb -O dts thor-nomap.dtb > "$W/a.dts" 2>/dev/null
dtc -q -I dtb -O dts sm8475-xiaomi-thor-614b.dtb > "$W/b.dts" 2>/dev/null
echo "=== 行数 ==="; wc -l "$W/a.dts" "$W/b.dts"
echo "=== 差异（去掉 phandle 噪声）==="
diff -u "$W/a.dts" "$W/b.dts" | grep -E '^[+-]' | grep -vE '^\+\+\+|^---' | grep -vE 'phandle' | head -200
rm -rf "$W"