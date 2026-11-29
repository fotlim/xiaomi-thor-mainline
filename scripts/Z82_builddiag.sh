#!/bin/bash
# Z82: diagnose the "idle freeze".
#
# Variant A (rcu1..3): add kernel.panic_on_rcu_stall=1 -- if the freeze is an
#   RCU stall the kernel will PANIC instead of hanging, and the measured delay
#   will jump from ~160 s (watchdog) to (stall-detect + 10 s panic + reboot).
#
# Variant B (dma1..3): copy the vendor's stability flags
#   disable_dma32=on swiotlb=noforce -- 12 GB of RAM split by ZONE_DMA32 is a
#   classic source of DMA trouble, and the vendor kernel explicitly turns it off.
set -e
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BASE="console=tty0 loglevel=8 ignore_loglevel panic=10 iomem=relaxed fbcon=font:TER16x32"

echo "=== variant A: panic_on_rcu_stall ==="
export BOOTARGS="$BASE kernel.panic_on_rcu_stall=1"
bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-step" "$S/init_p83.c" 150 "$O/thor-nomap.dtb" "$O/boot/thor-rcu1.img"
cp -f "$O/boot/thor-rcu1.img" "$O/boot/thor-rcu2.img"
cp -f "$O/boot/thor-rcu1.img" "$O/boot/thor-rcu3.img"

echo "=== variant B: vendor dma flags ==="
export BOOTARGS="$BASE disable_dma32=on swiotlb=noforce"
bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-step" "$S/init_p83.c" 150 "$O/thor-nomap.dtb" "$O/boot/thor-dma1.img"
cp -f "$O/boot/thor-dma1.img" "$O/boot/thor-dma2.img"
cp -f "$O/boot/thor-dma1.img" "$O/boot/thor-dma3.img"

echo "built rcu1..3 and dma1..3"