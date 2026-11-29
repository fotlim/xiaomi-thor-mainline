#!/bin/bash
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
export BOOTARGS='console=tty0 loglevel=7 panic=10 iomem=relaxed'

bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-step" "$S/init_p45.c" 400 \
  "$O/thor-final.dtb" "$O/boot/thor-iotest.img" 7 2>&1 | tail -2
printf 'iotest\n' > "$O/probes.txt"
ls -l "$O/boot/thor-iotest.img"