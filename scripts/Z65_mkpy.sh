#!/bin/bash
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
export BOOTARGS='console=tty0 loglevel=7 panic=10 iomem=relaxed'

bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-step" "$S/init_p63.c" 200 \
  "$O/thor-final.dtb" "$O/boot/thor-py.img" 7 >/dev/null 2>&1
echo "py -> $(stat -c%s "$O/boot/thor-py.img")"
printf 'py\n' > "$O/probes.txt"
cat "$O/probes.txt"