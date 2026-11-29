#!/bin/bash
# 把原厂 dtb 全部反编译成 dts，落到 F:\thor\work\dts-mainline\dt
set -o pipefail
SRC="/mnt/c/Users/user/Documents/deepseek-harness/安卓开发/thor-woa/raw"
DST="/mnt/f/thor/work/dts-mainline/dt"
mkdir -p "$DST"
cd "$SRC" || exit 1

echo "=== thor overlay (dtbo_35) ==="
dtc -I dtb -O dts -o "$DST/thor_board_dtbo.dts" "$SRC/dtbo_35.dtb" 2>"$DST/thor_board_dtbo.err"
echo "dtc exit=$? size=$(stat -c%s "$DST/thor_board_dtbo.dts" 2>/dev/null)"

echo "=== base dtb models ==="
for f in "$SRC"/vb_*.dtb; do
  base=$(basename "$f")
  model=$(dtc -I dtb -O dts "$f" 2>/dev/null | grep -m1 'model =' | sed 's/.*model = //')
  comp=$(dtc -I dtb -O dts "$f" 2>/dev/null | grep -m1 'compatible = ' | sed 's/.*compatible = //')
  echo "$base  size=$(stat -c%s "$f")  model=$model  compatible=$comp"
done