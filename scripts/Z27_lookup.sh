#!/bin/bash
cd /home/builder/thor-mainline/linux || exit 1

echo "=== ufshcd.c 1030-1100 ==="
sed -n '1030,1100p' drivers/ufs/core/ufshcd.c
echo
echo "=== 谁调用这段（函数名） ==="
awk 'NR<=1060 && /^[a-zA-Z].*\(/{name=$0} END{}' drivers/ufs/core/ufshcd.c
grep -n 'ufshcd_update_evt_hist\|^static[ a-z]*ufshcd_init_clk\|^static[ a-z]*ufshcd_set_clk' drivers/ufs/core/ufshcd.c | head
echo
echo "=== DTS 里 ufshc 节点 ==="
grep -n -A24 '^&ufs_mem_hc' /mnt/f/thor/work/dts-mainline/out/sm8475-xiaomi-thor.dts