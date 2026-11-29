#!/bin/bash
# ZDP: USB console 正式版镜像（p143 + vendor 复位极性），WD=900（15 分钟窗口）
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614usb2" "$S/init_p143.c" 900 \
	"$O/thor-usbh2.dtb" "$O/boot/thor-ucon.img" >/dev/null 2>&1
ls -l "$O/boot/thor-ucon.img"
echo "built ucon (p143 + ACTIVE_HIGH, WD=900)"