#!/bin/bash
# Z84: same lockup kernel, plus kernel.panic_on_rcu_stall=1.
#   If the idle freeze is an RCU stall (a CPU that stopped reporting quiescent
#   states -- exactly what a broken hrtimer/wakeup looks like) this turns it
#   into a panic, and the delay channel will see it.
set -e
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
export BOOTARGS="console=tty0 loglevel=8 ignore_loglevel panic=10 iomem=relaxed fbcon=font:TER16x32 kernel.panic_on_rcu_stall=1"
bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-lk" "$S/init_p83.c" 150 "$O/thor-nomap.dtb" "$O/boot/thor-rst1.img"
cp -f "$O/boot/thor-rst1.img" "$O/boot/thor-rst2.img"
cp -f "$O/boot/thor-rst1.img" "$O/boot/thor-rst3.img"
echo "built rst1..3"