#!/bin/bash
# phy_lock.sh: 找 7nm DSI PHY 的 PLL lock / 状态寄存器，并读几个
K=/mnt/f/thor/work/kernels/linux-6.14
X=$K/drivers/gpu/drm/msm/registers/display/dsi_phy_7nm.xml
echo "=== 7nm PHY 寄存器（0x000-0x200 段 + 全局）==="
grep -oE '<reg32 offset="0x[0-9a-f]+" name="[A-Z_0-9]+"' "$X" | sed 's/<reg32 offset="//; s/" name="/   /; s/"$//' | head -30
echo
echo "=== 驱动里 lock 的检查 ==="
grep -n 'lock' $K/drivers/gpu/drm/msm/dsi/phy/dsi_phy_7nm.c | head -10