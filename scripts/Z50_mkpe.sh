#!/bin/bash
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
export BOOTARGS='console=tty0 loglevel=7 panic=10 iomem=relaxed'

echo "=== PE: 8 秒读一次 + 35 秒读一次 ==="
bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-step" "$S/init_p49.c" 400 \
  "$O/thor-final.dtb" "$O/boot/thor-pe.img" 7 >/dev/null 2>&1
echo "pe -> $(stat -c%s "$O/boot/thor-pe.img")"
printf 'pe\n' > "$O/probes.txt"
cat "$O/probes.txt"