#!/bin/bash
cd /home/builder/thor-mainline/linux || exit 1
F=drivers/clk/qcom/gcc-sm8450.c

echo "=== UFS 相关 clk_src 定义 ==="
grep -n 'ufs_phy_axi_clk_src\|ufs_phy_unipro_core_clk_src\|ufs_phy_ice_core_clk_src\|ufs_phy_ahb_clk_src' "$F" | head -20

echo
echo "=== 它们的 struct 定义 ==="
awk '/GCC_UFS_PHY_AXI_CLK_SRC\]/,/},/' "$F" | head -20
echo "---"
awk '/GCC_UFS_PHY_UNIPRO_CORE_CLK_SRC\]/,/},/' "$F" | head -20

echo
echo "=== parent_map 定义 ==="
grep -n -A8 'gcc_parent_map_0 = {\|gcc_parent_map_1 = {\|gcc_parent_map_2 = {' "$F" | head -40