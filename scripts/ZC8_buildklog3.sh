#!/bin/bash
# ZC8: 用 thor-usb2.dtb 取完整日志（p130 落盘）
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BASE="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M"
DTB="${2:-$O/thor-usb2.dtb}"
NAME="${1:-klog3}"

BOOTARGS="$BASE" bash "$S/E4_build_logdump.sh" \
	"$O/boot/Image-thor-614usb" "$S/init_p130.c" 90 \
	"$DTB" "$O/boot/thor-$NAME.img" >/dev/null 2>&1
ls -l "$O/boot/thor-$NAME.img"
echo "built $NAME (p130 drain, WD=90, dtb=$DTB)"