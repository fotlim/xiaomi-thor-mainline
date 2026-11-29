#!/bin/bash
# 把 cape base dtb 与 thor 板级 overlay 合并，得到接近真机视角的完整 DT
set -o pipefail
SRC="/mnt/c/Users/user/Documents/deepseek-harness/安卓开发/thor-woa/raw"
DST="/mnt/f/thor/work/dts-mainline/dt"
cd "$DST" || exit 1

for base in vb_00 vb_01 vb_02; do
  echo "=== merge $base + dtbo_35 ==="
  fdtoverlay -i "$SRC/$base.dtb" -o "merged_$base.dtb" "$SRC/dtbo_35.dtb"
  rc=$?
  echo "fdtoverlay exit=$rc"
  if [ $rc -eq 0 ]; then
    dtc -I dtb -O dts -o "merged_$base.dts" "merged_$base.dtb" 2> "merged_$base.err"
    echo "dtc exit=$? size=$(stat -c%s "merged_$base.dts" 2>/dev/null)"
    echo "model: $(grep -m1 'model =' "merged_$base.dts")"
    echo "root compatible: $(grep -m1 'compatible = ' "merged_$base.dts")"
  fi
done