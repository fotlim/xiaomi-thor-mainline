#!/bin/bash
# ZC16: 8-slot 步骤追踪镜像（p133），WD=90
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614usb2" "$S/init_p133.c" 90 \
	"$O/thor-nodrm614c.dtb" "$O/boot/thor-steps8.img" >/dev/null 2>&1
ls -l "$O/boot/thor-steps8.img"
echo "built steps8 (p133, WD=90)"