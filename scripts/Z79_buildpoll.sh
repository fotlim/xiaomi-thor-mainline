#!/bin/bash
# Z79: same minimal probe, but boot with idle=poll so the CPU never enters
# an idle state.  If the random hangs disappear, cpuidle/PSCI suspend is the
# root cause of the "background" freeze.
set -e
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
export BOOTARGS="console=tty0 loglevel=8 ignore_loglevel panic=10 iomem=relaxed fbcon=font:TER16x32 idle=poll"
bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-step" "$S/init_p83.c" 150 "$O/thor-mt1.dtb" "$O/boot/thor-poll1.img"
cp -f "$O/boot/thor-poll1.img" "$O/boot/thor-poll2.img"
cp -f "$O/boot/thor-poll1.img" "$O/boot/thor-poll3.img"
echo "built poll1..3"