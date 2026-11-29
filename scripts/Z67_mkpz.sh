#!/bin/bash
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
export BOOTARGS='console=tty0 loglevel=7 panic=0 iomem=relaxed'

bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-step" "$S/init_p64.c" 900 \
  "$O/thor-final.dtb" "$O/boot/thor-pz.img" 7 >/dev/null 2>&1
echo "pz -> $(stat -c%s "$O/boot/thor-pz.img")"
printf 'pz\n' > "$O/probes.txt"
cat "$O/probes.txt"