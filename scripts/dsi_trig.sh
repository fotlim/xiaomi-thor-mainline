#!/bin/bash
# dsi_trig.sh: 看 dsi.xml 里 TRIG_CTRL / CMD_DMA_CTRL 的位定义
K=/mnt/f/thor/work/kernels/linux-6.14
X=$K/drivers/gpu/drm/msm/registers/display/dsi.xml
echo "=== TRIG_CTRL (0x01c) ==="
awk '/name="TRIG_CTRL"/{f=1} f{print} f&&/<\/reg32>/{exit}' "$X"
echo
echo "=== CMD_DMA_CTRL ==="
awk '/name="CMD_DMA_CTRL"/{f=1} f{print} f&&/<\/reg32>/{exit}' "$X"
echo
echo "=== 用到这些位的代码位置 ==="
grep -n 'DSI_TRIG_CTRL\|DSI_CMD_DMA_CTRL' $K/drivers/gpu/drm/msm/dsi/dsi_host.c | head -10