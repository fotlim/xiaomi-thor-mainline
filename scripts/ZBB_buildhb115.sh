#!/bin/bash
# ZBB: 关键时刻心跳镜像（p115），6.14 + 交付 DTB，T=60，WD=100
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BASE="console=tty0 loglevel=8 ignore_loglevel panic=10 iomem=relaxed"

BOOTARGS="$BASE" bash "$S/E4_build_logdump.sh" \
	"$O/boot/Image-thor-614" "$S/init_p115.c" 100 \
	"$O/sm8475-xiaomi-thor-614b.dtb" "$O/boot/thor-hb115.img"
echo "built hb115 (p115, T=60, WD=100)"