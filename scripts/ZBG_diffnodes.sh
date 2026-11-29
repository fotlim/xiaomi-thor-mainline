#!/bin/bash
# ZBG: 只看节点增减 + 非 coresight 属性差异
O=/mnt/f/thor/work/dts-mainline/out
W=$(mktemp -d)
cd "$O" || exit 1
dtc -q -I dtb -O dts thor-nomap.dtb > "$W/a.dts" 2>/dev/null
dtc -q -I dtb -O dts sm8475-xiaomi-thor-614b.dtb > "$W/b.dts" 2>/dev/null

echo "=== 只在 nomap 出现的节点 ==="
grep -oE '^\t*[a-zA-Z0-9,._@-]+ \{' "$W/a.dts" | sed 's/[ \t]*{//' | sort > "$W/an"
grep -oE '^\t*[a-zA-Z0-9,._@-]+ \{' "$W/b.dts" | sed 's/[ \t]*{//' | sort > "$W/bn"
comm -23 "$W/an" "$W/bn" | sort -u | head -60
echo "=== 只在 614b 出现的节点 ==="
comm -13 "$W/an" "$W/bn" | sort -u | head -60
echo "=== 属性差异（排除 coresight 大块）==="
diff -u "$W/a.dts" "$W/b.dts" | grep -E '^[+-]\s+[a-z0-9,-]+ =' | grep -vE 'phandle|remote-endpoint|clock-frequency' | sort | uniq -c | sort -rn | head -40
echo "=== clock-frequency 上下文 ==="
grep -n -B6 '0x7ffc' "$W/b.dts" | head -20
rm -rf "$W"