#!/bin/bash
# audio_vendor.sh: 从 vendor live DT 里找音频拓扑
L=/tmp/livedt
echo "=== cs35l41 / wsa / amp / sound 节点 ==="
find "$L" -type d \( -iname "*cs35l*" -o -iname "*wsa88*" -o -iname "*amp*" -o -iname "*spk*" -o -iname "*sound*" -o -iname "*lpass*" \) 2>/dev/null \
	| grep -vE 'tpdm|cpas|cam|mdss' | head -25

echo
echo "=== sound 节点属性 ==="
for d in $(find "$L" -maxdepth 2 -type d -iname "*sound*" 2>/dev/null | head -4); do
	echo "--- $d"
	ls "$d" 2>/dev/null | head -20
done

echo
echo "=== swr/soundwire 节点 ==="
find "$L/soc" -maxdepth 1 -type d -iname "*swr*" 2>/dev/null | head -8
find "$L/soc" -maxdepth 1 -type d -iname "*soundwire*" 2>/dev/null | head -8