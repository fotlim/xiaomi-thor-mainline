#!/bin/bash
K=/mnt/f/thor/work/kernels/linux-6.14
X=$K/drivers/gpu/drm/msm/registers/display/dsi.xml
echo "=== CTRL (0x00) 位域 ==="
awk '/<reg32 offset="0x00000" name="CTRL"/{f=1} f{print} f&&/<\/reg32>/{exit}' "$X"
echo
echo "=== STATUS0 / LANE_STATUS / CMD_MDP_STREAM0 位域 ==="
awk '/<reg32 offset="0x00004" name="STATUS0"/{f=1} f{print} f&&/<\/reg32>/{exit}' "$X"
awk '/name="LANE_STATUS"/{f=1} f{print} f&&/<\/reg32>/{exit}' "$X"
awk '/name="CMD_MDP_STREAM0_CTRL"/{f=1} f{print} f&&/<\/reg32>/{exit}' "$X"
awk '/name="CMD_MDP_STREAM0_TOTAL"/{f=1} f{print} f&&/<\/reg32>/{exit}' "$X"