#!/bin/bash
K=/mnt/f/thor/work/kernels/linux-6.14
F=$K/drivers/ufs/core/ufshcd.c
echo "=== ufshcd_init_clocks (6.14) ==="
sed -n '/static int ufshcd_init_clocks/,/^}/p' "$F" | head -60
echo
echo "=== any clk_set_rate in init_clocks area ==="
grep -n 'ufshcd_set_clk_freq\|clk_set_rate' "$F" | head -20