#!/bin/bash
# ZB8: 心跳探针，跑在 6.14 交付内核上（6.13 的 /dev/sda 可能根本不存在）
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BASE="console=tty0 loglevel=8 ignore_loglevel panic=10 iomem=relaxed"

BOOTARGS="$BASE" bash "$S/E4_build_logdump.sh" \
	"$O/boot/Image-thor-614" "$S/init_p110.c" 200 \
	"$O/sm8475-xiaomi-thor-614b.dtb" "$O/boot/thor-hbp6.img" >/dev/null 2>&1
ls -l "$O/boot/thor-hbp6.img"
echo "built hbp6 (6.14 + 614b dtb, WD=200)"