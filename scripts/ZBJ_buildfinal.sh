#!/bin/bash
# ZBJ: 交付组合基线（p83：两次 30s sleep），换内核时改这里
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
IMG=${1:-$O/boot/Image-thor-614}
BOOTARGS="loglevel=8 ignore_loglevel panic=10 log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$IMG" "$S/init_p83.c" 100 \
	"$O/sm8475-xiaomi-thor-614b.dtb" "$O/boot/thor-zbfinal.img" >/dev/null 2>&1
md5sum "$O/sm8475-xiaomi-thor-614b.dtb"
echo "built zbfinal from $IMG (p83, T=60, WD=100 -> expect 73.6)"