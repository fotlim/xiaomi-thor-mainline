#!/bin/bash
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
export BOOTARGS='console=tty0 loglevel=7 panic=10 iomem=relaxed'

echo "=== PG: 只读解析 GPT 找 misc ==="
bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-step" "$S/init_p50.c" 400 \
  "$O/thor-final.dtb" "$O/boot/thor-pg.img" 7 >/dev/null 2>&1
echo "pg -> $(stat -c%s "$O/boot/thor-pg.img")"
printf 'pg\n' > "$O/probes.txt"
cat "$O/probes.txt"