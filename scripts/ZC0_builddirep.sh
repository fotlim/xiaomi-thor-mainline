#!/bin/bash
# ZC0: 目录打开诊断镜像（p126），WD=60
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BASE="console=tty0 loglevel=8 ignore_loglevel panic=10 iomem=relaxed"

BOOTARGS="$BASE" bash "$S/E4_build_logdump.sh" \
	"$O/boot/Image-thor-614usb" "$S/init_p126.c" 60 \
	"$O/thor-usbnr.dtb" "$O/boot/thor-direp.img" >/dev/null 2>&1
ls -l "$O/boot/thor-direp.img"
echo "built direp (p126, WD=60)"