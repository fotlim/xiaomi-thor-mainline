#!/bin/bash
# ZC3: 无 console 全量日志（p130，512 KiB 双 slot 落盘）
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BASE="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M"

BOOTARGS="$BASE" bash "$S/E4_build_logdump.sh" \
	"$O/boot/Image-thor-614usb" "$S/init_p130.c" 90 \
	"$O/thor-nodrm614.dtb" "$O/boot/thor-klog2.img"
ls -l "$O/boot/thor-klog2.img"
echo "built klog2 (p130, WD=90, nodrm dtb, no console, log_buf_len=4M)"