#!/bin/bash
# ZBZ: sys 实况报告镜像（p125），新内核 + 指定 DTB，WD=90
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BASE="console=tty0 loglevel=8 ignore_loglevel panic=10 iomem=relaxed"
DTB="${2:-$O/thor-usbnr.dtb}"
NAME="${1:-rep}"

BOOTARGS="$BASE" bash "$S/E4_build_logdump.sh" \
	"$O/boot/Image-thor-614usb" "$S/init_p125.c" 90 \
	"$DTB" "$O/boot/thor-$NAME.img" >/dev/null 2>&1
ls -l "$O/boot/thor-$NAME.img"
echo "built $NAME (p125, WD=90, dtb=$DTB)"