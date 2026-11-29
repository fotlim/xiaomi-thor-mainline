#!/bin/bash
K=/home/builder/thor-mainline/linux
echo "=== phy-qcom-qmp-ufs.c 的 of_match 里有哪些 SoC ==="
grep -n "compatible" "$K/drivers/phy/qualcomm/phy-qcom-qmp-ufs.c" | head -30
echo
echo "=== 是否有 sm8475 / sm8450 条目 ==="
grep -n "sm8475\|sm8450\|qmp-ufs-phy\"" "$K/drivers/phy/qualcomm/phy-qcom-qmp-ufs.c" | head -20
echo
echo "=== 我们 DTB 里 PHY 的 compatible ==="
python3 - <<'PY'
import libfdt
f = libfdt.Fdt(bytearray(open('/mnt/f/thor/work/dts-mainline/out/sm8475-xiaomi-thor.dtb','rb').read()))
p = f.path_offset('/soc@0/phy@1d80000')
raw = bytes(f.getprop(p, 'compatible'))
print(' ', [x.decode() for x in raw.split(b'\0') if x])
p2 = f.path_offset('/soc@0/ufshc@1d84000')
raw2 = bytes(f.getprop(p2, 'compatible'))
print('  ufshc:', [x.decode() for x in raw2.split(b'\0') if x])
PY
echo
echo "=== ufs_qcom 驱动的 of_match 里有哪些 SoC ==="
grep -n "compatible" "$K/drivers/ufs/host/ufs-qcom.c" | head -20