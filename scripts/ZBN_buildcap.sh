#!/bin/bash
# ZBN: 能力位图探针（p121），6.14 + 交付 DTB，WD=110
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BASE="console=tty0 loglevel=8 ignore_loglevel panic=10 iomem=relaxed"

BOOTARGS="$BASE" bash "$S/E4_build_logdump.sh" \
	"$O/boot/Image-thor-614" "$S/init_p121.c" 110 \
	"$O/sm8475-xiaomi-thor-614b.dtb" "$O/boot/thor-cap.img" >/dev/null 2>&1
ls -l "$O/boot/thor-cap.img"
echo "built cap (p121, WD=110; T = 20 + bits)"