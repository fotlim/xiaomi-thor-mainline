#!/bin/bash
K=/home/builder/thor-mainline/linux
N=/mnt/f/thor/work/kernels/linux-6.14
echo "=== 6.13-next around line 9331 ==="
sed -n '9300,9340p' "$K/drivers/ufs/core/ufshcd.c"
echo
echo "=== 6.14: ufshcd_setup_clocks(hba, true) call sites ==="
grep -n 'ufshcd_setup_clocks(hba, true)' "$N/drivers/ufs/core/ufshcd.c"
echo
echo "=== 6.14: ufshcd_hba_init ==="
sed -n '/static int ufshcd_hba_init/,/^}/p' "$N/drivers/ufs/core/ufshcd.c" | head -60