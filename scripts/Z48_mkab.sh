#!/bin/bash
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
export BOOTARGS='console=tty0 loglevel=7 panic=10 iomem=relaxed'
K="$O/boot/Image-thor-step"

echo "=== PA: 当前 DTB（有没有 sda11） ==="
bash "$S/E4_build_logdump.sh" "$K" "$S/init_p46.c" 400 "$O/thor-final.dtb" "$O/boot/thor-pa.img" 7 >/dev/null 2>&1
echo "pa -> $(stat -c%s "$O/boot/thor-pa.img")"

echo "=== PB: 删掉 ufshc 的 iommus（DMA 不走 SMMU） ==="
python3 "$S/dtb_variant.py" "$O/thor-final.dtb" "$O/var-nosmmu.dtb" \
  --del /soc@0/ufshc@1d84000/iommus || exit 1
bash "$S/E4_build_logdump.sh" "$K" "$S/init_p46.c" 400 "$O/var-nosmmu.dtb" "$O/boot/thor-pb.img" 7 >/dev/null 2>&1
echo "pb -> $(stat -c%s "$O/boot/thor-pb.img")"

printf 'pa\npb\n' > "$O/probes.txt"
cat "$O/probes.txt"