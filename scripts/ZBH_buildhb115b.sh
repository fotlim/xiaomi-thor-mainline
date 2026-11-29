#!/bin/bash
# ZBH: 关键时刻心跳，跑在"会挂"的那套上（6.13-next + thor-nomap.dtb）
#   已经证明：6.13 挂 3/3，6.14 不挂 2/2（同 DTB 交叉验证过，是内核的锅）
#   现在只问：6.13 挂的时候，内核在 uptime 多少秒还活着？
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BASE="console=tty0 loglevel=8 ignore_loglevel panic=10 iomem=relaxed"

BOOTARGS="$BASE" bash "$S/E4_build_logdump.sh" \
	"$O/boot/Image-thor-step" "$S/init_p115.c" 100 \
	"$O/thor-nomap.dtb" "$O/boot/thor-hb115b.img"
echo "built hb115b (p115 on 6.13-next + nomap, T=60, WD=100)"