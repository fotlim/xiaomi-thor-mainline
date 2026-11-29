#!/bin/bash
# ZBA: 心跳镜像（p114），6.14 内核 + 交付 DTB，WD=200
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BASE="console=tty0 loglevel=8 ignore_loglevel panic=10 iomem=relaxed"

BOOTARGS="$BASE" bash "$S/E4_build_logdump.sh" \
	"$O/boot/Image-thor-614" "$S/init_p114.c" 200 \
	"$O/sm8475-xiaomi-thor-614b.dtb" "$O/boot/thor-hb114.img"
echo "built hb114 (p114, WD=200)"