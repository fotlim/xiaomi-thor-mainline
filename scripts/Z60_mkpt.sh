#!/bin/bash
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
export BOOTARGS='console=tty0 loglevel=8 iomem=relaxed'

bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-step" "$S/init_p58.c" 1800 \
  "$O/thor-final.dtb" "$O/boot/thor-pt.img" 7 2>&1 | tail -2
echo "pt -> $(stat -c%s "$O/boot/thor-pt.img")"
printf 'pt\n' > "$O/probes.txt"
cat "$O/probes.txt"