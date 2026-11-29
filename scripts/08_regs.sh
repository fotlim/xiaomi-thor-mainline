#!/bin/bash
# 导出 thor 实际用到的那几路 regulator 的下游定义（名字/电压范围/供电拓扑）
set -o pipefail
DTS=/mnt/f/thor/work/dts-mainline/dt/merged_vb_01.dts
F=/mnt/f/thor/work/dts-mainline/facts
Q="python3 /mnt/f/thor/work/dts-mainline/scripts/dtsq.py $DTS"
OUT="$F/downstream-regulators.txt"
: > "$OUT"

for n in \
  smpb10 smpb11 smpb12 ldob2 ldob5 ldob7 ldob9 \
  smpc1 bobc1 ldoc2 ldoc9 ldoc10 \
  smpe2 smpe3 ldoe7 \
  smph3 ldoh2 ldoh3 ldoh4 ; do
  node=$( $Q find "rpmh-regulator-$n" | head -1 | awk '{print $1}' )
  [ -z "$node" ] && { echo "== $n  (未找到)" >> "$OUT"; continue; }
  # 取该 regulator 本体（rpmh-regulator-xxx/regulator-...）
  $Q subtree "$node" >> "$OUT" 2>&1
  echo "" >> "$OUT"
done

echo "== 供电拓扑（vdd-*-supply 归属）==" >> "$OUT"
grep -nE 'vdd-(s|l|bob|em)|\b(bob|l[0-9]+|s[0-9]+)-supply' "$DTS" | head -40 >> "$OUT"
wc -l "$OUT"
sed -n '1,120p' "$OUT"