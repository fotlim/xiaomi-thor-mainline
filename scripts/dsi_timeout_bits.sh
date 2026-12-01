#!/bin/bash
# dsi_timeout_bits.sh: TIMEOUT_STATUS 的位定义
K=/mnt/f/thor/work/kernels/linux-6.14
X=$K/drivers/gpu/drm/msm/registers/display/dsi.xml
echo "=== TIMEOUT_STATUS 位域 ==="
awk '/name="TIMEOUT_STATUS"/{f=1} f{print} f&&/<\/reg32>/{exit}' "$X"
echo
echo "=== PHY timing 计算（7nm）==="
grep -n -A25 'static int dsi_phy_7nm_calc_timing_params' $K/drivers/gpu/drm/msm/dsi/phy/dsi_phy_7nm.c | head -35