#!/bin/bash
# ZB9: 通道自检镜像（p113），6.14 内核 + 交付 DTB
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BASE="console=tty0 loglevel=8 ignore_loglevel panic=10 iomem=relaxed"

BOOTARGS="$BASE" bash "$S/E4_build_logdump.sh" \
	"$O/boot/Image-thor-614" "$S/init_p113.c" 120 \
	"$O/sm8475-xiaomi-thor-614b.dtb" "$O/boot/thor-zbchk.img" >/dev/null 2>&1
ls -l "$O/boot/thor-zbchk.img"
echo "built zbchk (p113, WD=120)"