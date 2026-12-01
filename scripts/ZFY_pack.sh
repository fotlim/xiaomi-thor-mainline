#!/bin/bash
# ZFY: 通用打包脚本  $1=Image名  $2=dtb名  $3=输出名
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
IMG=${1:-Image-thor-614v5}
DTB=${2:-thor-panel10.dtb}
OUT=${3:-thor-v5.img}
WD=${4:-3600}
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/$IMG" "$S/init_p178.c" "$WD" \
	"$O/$DTB" "$O/boot/$OUT" >/dev/null 2>&1
ls -l "$O/boot/$OUT"
echo "built $OUT from $IMG + $DTB"
