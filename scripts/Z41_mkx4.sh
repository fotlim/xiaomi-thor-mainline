#!/bin/bash
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
export BOOTARGS='console=tty0 loglevel=7 panic=300 iomem=relaxed'
IMG="$O/boot/Image-thor-pin"

echo "=== X4: ufshc 关 + uart7(serial) 关 ==="
python3 "$S/dtb_variant.py" "$O/var-x1.dtb" "$O/var-x4.dtb" \
  --set /soc@0/geniqup@9c0000/serial@99c000/status=disabled || exit 1
bash "$S/E4_build_logdump.sh" "$IMG" "$S/init_p7.c" 400 "$O/var-x4.dtb" "$O/boot/thor-x4.img" 7 >/dev/null 2>&1
ls -l "$O/boot/thor-x3.img" "$O/boot/thor-x4.img"

echo "=== 探测清单 ==="
printf 'x3\nx4\n' > "$O/probes.txt"
cat "$O/probes.txt"