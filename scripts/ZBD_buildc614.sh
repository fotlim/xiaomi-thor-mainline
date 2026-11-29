#!/bin/bash
# ZBD: 同一时刻的对照 —— p83（纯睡）跑在 6.14 + 交付 DTB 上
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BASE="console=tty0 loglevel=8 ignore_loglevel panic=10 iomem=relaxed"

BOOTARGS="$BASE" bash "$S/E4_build_logdump.sh" \
	"$O/boot/Image-thor-614" "$S/init_p83.c" 100 \
	"$O/sm8475-xiaomi-thor-614b.dtb" "$O/boot/thor-c614.img" >/dev/null 2>&1
ls -l "$O/boot/thor-c614.img"
echo "built c614 (p83 on 6.14+614b, WD=100)"