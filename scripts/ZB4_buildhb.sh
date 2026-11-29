#!/bin/bash
# ZB4: 心跳探针镜像（WD=200，心跳跑到 188 s）
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BASE="console=tty0 loglevel=8 ignore_loglevel panic=10 iomem=relaxed"

BOOTARGS="$BASE" bash "$S/E4_build_logdump.sh" \
	"$O/boot/Image-thor-step" "$S/init_p110.c" 200 \
	"$O/thor-nomap.dtb" "$O/boot/thor-hbp.img" >/dev/null 2>&1
ls -l "$O/boot/thor-hbp.img"
echo "built hbp (WD=200, heartbeat 90x2s)"