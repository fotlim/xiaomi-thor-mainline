#!/bin/bash
# Z86: kill tickless entirely (nohz=off + highres=off).
# If the freeze is the tick stopping and never restarting, forcing a periodic
# tick at 100 Hz keeps the timer interrupt alive forever.
set -e
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
export BOOTARGS="console=tty0 loglevel=8 ignore_loglevel panic=10 iomem=relaxed fbcon=font:TER16x32 nohz=off highres=off"
bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-step" "$S/init_p83.c" 150 "$O/thor-nomap.dtb" "$O/boot/thor-nhz1.img"
cp -f "$O/boot/thor-nhz1.img" "$O/boot/thor-nhz2.img"
cp -f "$O/boot/thor-nhz1.img" "$O/boot/thor-nhz3.img"
echo "built nhz1..3"