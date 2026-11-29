#!/bin/bash
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
export BOOTARGS='console=tty0 loglevel=7 panic=10 iomem=relaxed'

echo "=== PL: 把日志写进 mtdoops(+8MB) ==="
bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-step" "$S/init_p51.c" 400 \
  "$O/thor-final.dtb" "$O/boot/thor-pl.img" 7 >/dev/null 2>&1
echo "pl -> $(stat -c%s "$O/boot/thor-pl.img")"
printf 'pl\n' > "$O/probes.txt"
cat "$O/probes.txt"