#!/bin/bash
# lane_check.sh: 看 LANE_SWAP_CTRL 的位域 + DTB 里 port@1 endpoint 的属性
K=/mnt/f/thor/work/kernels/linux-6.14
O=/mnt/f/thor/work/dts-mainline/out
echo "=== LANE_SWAP_CTRL 定义 ==="
awk '/name="LANE_SWAP_CTRL"/{f=1} f{print} f&&/<\/reg32>/{exit}' "$K/drivers/gpu/drm/msm/registers/display/dsi.xml"
echo
echo "=== DTB 里 dsi@ae94000 的 port@1 endpoint ==="
dtc -I dtb -O dts "$O/thor-panel5.dtb" 2>/dev/null | sed -n '/dsi@ae94000/,/^			phy@ae94400/p' | grep -A8 'port@1'
echo
echo "=== 面板节点的 port endpoint ==="
dtc -I dtb -O dts "$O/thor-panel5.dtb" 2>/dev/null | sed -n '/panel@0 {/,/};/p' | head -20