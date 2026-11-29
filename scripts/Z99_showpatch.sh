#!/bin/bash
K=/home/builder/thor-mainline/linux
F=$K/drivers/ufs/core/ufshcd.c

echo "=== 6.13-next patched ufshcd_init_clocks ==="
sed -n '/static int ufshcd_init_clocks/,/^}/p' "$F" | head -45

echo
echo "=== 6.13-next: where ufshcd_set_clk_freq is called ==="
grep -n 'ufshcd_set_clk_freq' "$F" | head

echo
echo "=== 6.13-next: ufshcd_hba_init tail ==="
sed -n '/static int ufshcd_hba_init/,/^}/p' "$F" | tail -30