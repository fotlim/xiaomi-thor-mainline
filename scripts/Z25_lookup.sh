#!/bin/bash
cd /home/builder/thor-mainline/linux || exit 1

echo "=== ufshcd_init 前 90 行 ==="
awk '/^int ufshcd_init\(|^static int ufshcd_init\(/,0' drivers/ufs/core/ufshcd.c | head -90

echo
echo "=== 我们 DTS 里 ufshc 有没有 OPP ==="
grep -n -A22 '&ufs_mem_hc' /mnt/f/thor/work/dts-mainline/out/sm8475-xiaomi-thor.dts