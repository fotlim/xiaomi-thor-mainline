#!/bin/bash
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
export BOOTARGS='console=tty0 loglevel=7 panic=0 iomem=relaxed'

bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-step" "$S/init_p65.c" 1800 \
  "$O/thor-nomap.dtb" "$O/boot/thor-render.img" 7 2>&1 | tail -2
echo "render -> $(stat -c%s "$O/boot/thor-render.img")"
printf 'render\n' > "$O/probes.txt"
cat "$O/probes.txt"