#!/bin/bash
# find_trig_tbl.sh: 找 dsi_ctrl_hw_cmn_init_cmddma_trig_ctrl 里那张 6 项表的地址与内容
K=/mnt/f/thor/work/dts-mainline/ref/vendor_mods
cd "$K" || exit 1
echo "=== 0x125c40-0x125c70 的重定位 ==="
aarch64-linux-gnu-objdump -r msm_drm.ko | awk '{ if (strtonum("0x" $1) >= 0x125c40 && strtonum("0x" $1) <= 0x125c70) print }'
echo
echo "=== 该函数符号附近的数据符号（找表） ==="
nm msm_drm.ko | sort | awk '{ if (strtonum("0x" $1) >= 0x124000 && strtonum("0x" $1) <= 0x126000) print }' | head -40
