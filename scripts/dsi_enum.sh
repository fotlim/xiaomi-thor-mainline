#!/bin/bash
# dsi_enum.sh: 看 dsi.xml 里 dsi_cmd_trigger 枚举值 + INTF/CTL 相关的 cmd 模式位
K=/mnt/f/thor/work/kernels/linux-6.14
X=$K/drivers/gpu/drm/msm/registers/display/dsi.xml
echo "=== dsi_cmd_trigger 枚举 ==="
awk '/<enum name="dsi_cmd_trigger"/{f=1} f{print} f&&/<\/enum>/{exit}' "$X"
echo
echo "=== 生成出来的宏（构建目录里如果有） ==="
H=$(find /dev/shm/linux-6.14 -name 'dsi.xml.h' 2>/dev/null | head -1)
if [ -n "$H" ]; then
	grep -E 'DSI_TRIG_CTRL_(TE|DMA_TRIGGER|MDP_TRIGGER)|TRIGGER_(NONE|SW|AUTO|CONT)' "$H" | head -12
else
	echo "(构建目录里没有 dsi.xml.h)"
fi