#!/bin/bash
# Z85: base probe with cpuidle *driver* disabled entirely.
#
# idle=poll only changes the governor; if the Qualcomm cpuidle/RSC backend is
# still loaded it can still be entered.  cpuidle.off=1 unregisters the driver so
# arch_cpu_idle() falls back to plain WFI.  If the freeze is RSC/SPM related,
# this should make the box stable.
set -e
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
export BOOTARGS="console=tty0 loglevel=8 ignore_loglevel panic=10 iomem=relaxed fbcon=font:TER16x32 cpuidle.off=1"
bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-step" "$S/init_p83.c" 150 "$O/thor-nomap.dtb" "$O/boot/thor-noidl1.img"
cp -f "$O/boot/thor-noidl1.img" "$O/boot/thor-noidl2.img"
cp -f "$O/boot/thor-noidl1.img" "$O/boot/thor-noidl3.img"
echo "built noidl1..3"