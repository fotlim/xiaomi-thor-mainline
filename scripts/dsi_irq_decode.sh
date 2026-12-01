#!/bin/bash
# dsi_irq_decode.sh: 解码 isr=0xaa20aa03 + 看 PHY timing 计算函数
K=/mnt/f/thor/work/kernels/linux-6.14
X=$K/drivers/gpu/drm/msm/registers/display/dsi.xml
echo "=== INTR_CTRL 位域 ==="
awk '/name="INTR_CTRL"/{f=1} f{print} f&&/<\/reg32>/{exit}' "$X"
echo
echo "=== 驱动里的 IRQ 宏 ==="
grep -n 'DSI_IRQ_' $K/drivers/gpu/drm/msm/dsi/dsi.h | head -20
echo
echo "=== dsi_phy_7nm.c 里的 timing 函数 ==="
grep -n 'timing\|TIMING' $K/drivers/gpu/drm/msm/dsi/phy/dsi_phy_7nm.c | head -25