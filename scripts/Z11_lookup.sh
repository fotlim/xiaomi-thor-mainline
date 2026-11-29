#!/bin/bash
cd /home/builder/thor-mainline/linux || exit 1

echo "=== phy-qcom-qmp-ufs.c 里的 regulator 用法 ==="
grep -n 'regulator\|vregs\|qmp_ufs_vreg' drivers/phy/qualcomm/phy-qcom-qmp-ufs.c | head -40

echo
echo "=== qmp_ufs_probe 片段 ==="
awk '/static int qmp_ufs_probe/,/^}/' drivers/phy/qualcomm/phy-qcom-qmp-ufs.c | head -60