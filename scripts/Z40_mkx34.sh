#!/bin/bash
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
export BOOTARGS='console=tty0 loglevel=7 panic=300 iomem=relaxed'
IMG="$O/boot/Image-thor-pin"

echo "=== X3: tlmm compatible 改回 sm8450 ==="
python3 "$S/dtb_variant.py" "$O/thor-ramoops.dtb" "$O/var-x3.dtb" \
  --set /soc@0/pinctrl@f100000/compatible=qcom,sm8450-tlmm || exit 1
bash "$S/E4_build_logdump.sh" "$IMG" "$S/init_p7.c" 400 "$O/var-x3.dtb" "$O/boot/thor-x3.img" 7 >/dev/null 2>&1
echo "x3 -> $(stat -c%s "$O/boot/thor-x3.img")"

echo "=== X4: ufshc 关 + serial 关 ==="
python3 "$S/dtb_variant.py" "$O/var-x1.dtb" "$O/var-x4.dtb" \
  --set /soc@0/serial@99c000/status=disabled 2>/dev/null || \
python3 "$S/dtb_variant.py" "$O/var-x1.dtb" "$O/var-x4.dtb" \
  --set /soc@0/serial@990000/status=disabled
bash "$S/E4_build_logdump.sh" "$IMG" "$S/init_p7.c" 400 "$O/var-x4.dtb" "$O/boot/thor-x4.img" 7 >/dev/null 2>&1
echo "x4 -> $(stat -c%s "$O/boot/thor-x4.img")"

echo "=== serial 节点路径确认 ==="
dtc -q -I dtb -O dts "$O/thor-ramoops.dtb" -o /tmp/s.dts
grep -n 'serial@99' /tmp/s.dts | head