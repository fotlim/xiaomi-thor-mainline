#!/bin/bash
# dump_sound.sh: dump vendor sound 节点
D=/tmp/livedt/soc/spf_core_platform/sound
echo "=== $D ==="
ls "$D" 2>/dev/null
echo
echo "=== 字符串属性 ==="
for f in "$D"/*; do
	b=$(basename "$f")
	if [ -f "$f" ]; then
		printf '%-28s ' "$b"
		xxd -p "$f" | tr -d '\n' | head -c 160
		echo
	fi
done
echo
echo "=== 是否有子节点 ==="
find "$D" -maxdepth 2 -type d 2>/dev/null | head -10