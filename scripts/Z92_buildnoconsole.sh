#!/bin/bash
# Z92: no fbcon console at all.
#
# The kmsg snapshots prove the kernel dies right after
#   "Console: switching to colour frame buffer device"
# because the fbcon draw path hangs and printk then blocks on the console lock,
# taking the whole system down with it.
#
# Point console= at a UART that does not exist, so nothing ever registers as a
# console driver: printk only lands in the ring buffer, our /dev/kmsg snapshots
# keep working, and there is no console lock to deadlock on.
set -e
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
export BOOTARGS="console=ttyAMA0,115200 loglevel=8 ignore_loglevel panic=10 iomem=relaxed"
bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-step" "$S/init_p93.c" 100 "$O/thor-splash.dtb" "$O/boot/thor-nocon.img"
echo "built nocon"