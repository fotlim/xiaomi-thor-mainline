#!/bin/bash
# ZGC_packdebug.sh: 打包时带上 drm.debug，用来观察 cmd-mode 每帧 kickoff 是否在跑
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
IMG=${1:-Image-thor-614tune}
DTB=${2:-thor-t720b10.dtb}
OUT=${3:-thor-dbgkick.img}
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M drm.debug=0x1ff" \
	bash "$S/E4_build_logdump.sh" "$O/boot/$IMG" "$S/init_p178.c" 3600 \
	"$O/$DTB" "$O/boot/$OUT" >/dev/null 2>&1
ls -l "$O/boot/$OUT"
