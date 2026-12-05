#!/bin/bash
L=/tmp/livedt
echo "=== hypervisor 子树全部节点 ==="
find "$L/hypervisor" -maxdepth 3 2>/dev/null
echo
echo "=== 每个节点属性 ==="
for d in $(find "$L/hypervisor" -maxdepth 3 -type d 2>/dev/null); do
	echo "--- ${d#$L/}"
	for f in "$d"/*; do
		[ -f "$f" ] || continue
		b=$(basename "$f")
		v=$(xxd -p "$f" | tr -d '\n')
		# 若像可打印字符串就显示文本
		txt=$(xxd -r -p <<< "$v" 2>/dev/null | tr -d '\0' | tr -dc '[:print:]')
		echo "   $b = 0x$v  [$txt]"
	done
done
echo
echo "=== 全 DT 里 resource-manager / msgq / gh 相关 compat ==="
grep -rl 'resource-manager\|gunyah\|gh-' "$L" 2>/dev/null | head -20