#!/bin/bash
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
export BOOTARGS='console=tty0 loglevel=7 panic=10 iomem=relaxed'

echo "=== 静默确认 /dev/fb0 ==="
bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-step" "$S/init_p68.c" 400 \
  "$O/thor-nomap.dtb" "$O/boot/thor-fbtest.img" 7 >/dev/null 2>&1
echo "fbtest -> $(stat -c%s "$O/boot/thor-fbtest.img")"

echo "=== 自绘渲染屏（30 分钟窗口） ==="
export BOOTARGS='console=tty0 loglevel=7 panic=0 iomem=relaxed'
bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-step" "$S/init_p65.c" 1800 \
  "$O/thor-nomap.dtb" "$O/boot/thor-render2.img" 7 2>&1 | tail -2
echo "render2 -> $(stat -c%s "$O/boot/thor-render2.img")"

printf 'fbtest\nrender2\n' > "$O/probes.txt"
cat "$O/probes.txt"