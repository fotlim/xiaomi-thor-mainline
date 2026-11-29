#!/bin/bash
D=/mnt/f/thor/work/dts-mainline/dt/merged_vb_01.dts
echo "=== 原厂 DT: ufshc 节点 ==="
awk '/ufshc@/,/^\t\t};/' "$D" | head -60
echo
echo "=== 原厂 DT: ufs phy 节点 ==="
awk '/ufsphy|qmp-ufs-phy/,/^\t\t};/' "$D" | head -40