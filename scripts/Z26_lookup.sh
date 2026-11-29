#!/bin/bash
cd /home/builder/thor-mainline/linux || exit 1

echo "=== ufshcd_hba_init ==="
awk '/^static int ufshcd_hba_init\(struct ufs_hba/,/^}/' drivers/ufs/core/ufshcd.c
echo
echo "=== ufshcd.c 里所有 clk_set_rate / dev_pm_opp_set_rate 调用点 ==="
grep -n 'clk_set_rate\|dev_pm_opp_set_rate\|ufshcd_opp_config_clks' drivers/ufs/core/ufshcd.c
echo
echo "=== 我们 DTS 的 ufshc 节点 ==="
sed -n '360,385p' /mnt/f/thor/work/dts-mainline/out/sm8475-xiaomi-thor.dts