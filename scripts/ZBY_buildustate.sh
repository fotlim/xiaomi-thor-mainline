#!/bin/bash
# ZBY: gadget 状态定位镜像（p124），新内核 + usbnr.dtb，WD=110
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BASE="console=tty0 loglevel=8 ignore_loglevel panic=10 iomem=relaxed"

BOOTARGS="$BASE" bash "$S/E4_build_logdump.sh" \
	"$O/boot/Image-thor-614usb" "$S/init_p124.c" 110 \
	"$O/thor-usbnr.dtb" "$O/boot/thor-ustate.img" >/dev/null 2>&1
ls -l "$O/boot/thor-ustate.img"
echo "built ustate (p124, WD=110; delay ≈ 47 + 5*code)"