#!/bin/bash
# dsi_regs.sh: 列出 dsi.xml 里的关键寄存器偏移（状态/控制类）
K=/mnt/f/thor/work/kernels/linux-6.14
X=$K/drivers/gpu/drm/msm/registers/display/dsi.xml
echo "=== dsi.xml 里各 reg32 的 offset/name（前 40）==="
grep -oE '<reg32 offset="0x[0-9a-f]+" name="[A-Z_0-9]+"' "$X" | sed 's/<reg32 offset="//; s/" name="/   /; s/"$//' | head -40