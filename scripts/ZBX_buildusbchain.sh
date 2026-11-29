#!/bin/bash
# ZBX: USB 链路定位镜像（p123），新内核 + usbnr.dtb
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BASE="console=tty0 loglevel=8 ignore_loglevel panic=10 iomem=relaxed"
DTB="${2:-$O/thor-usbnr.dtb}"
NAME="${1:-usbchain}"

BOOTARGS="$BASE" bash "$S/E4_build_logdump.sh" \
	"$O/boot/Image-thor-614usb" "$S/init_p123.c" 110 \
	"$DTB" "$O/boot/thor-$NAME.img" >/dev/null 2>&1
ls -l "$O/boot/thor-$NAME.img"
echo "built $NAME (p123, WD=110, dtb=$DTB; T = 20 + bits)"