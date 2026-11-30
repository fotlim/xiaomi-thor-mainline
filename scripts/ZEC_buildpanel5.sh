#!/bin/bash
# ZEC: console + paint 命令（p171）+ 带 endpoint 的面板 DTB
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
IMG=${1:-Image-thor-614dsp2}
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/$IMG" "$S/init_p171.c" 900 \
	"$O/thor-panel4.dtb" "$O/boot/thor-panel5.img" >/dev/null 2>&1
ls -l "$O/boot/thor-panel5.img"
echo "built thor-panel5.img"