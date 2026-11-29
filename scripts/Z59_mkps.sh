#!/bin/bash
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
export BOOTARGS='console=tty0 loglevel=7 panic=10 iomem=relaxed'

bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-step" "$S/init_p57.c" 400 \
  "$O/thor-final.dtb" "$O/boot/thor-ps.img" 7 >/dev/null 2>&1
echo "ps -> $(stat -c%s "$O/boot/thor-ps.img")"
printf 'ps\n' > "$O/probes.txt"
cat "$O/probes.txt"