#!/bin/bash
# ZE9: console + write 命令（p170）+ panel DTB，用于强制 bind 驱动看错误
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
IMG=${1:-Image-thor-614dsp2}
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/$IMG" "$S/init_p170.c" 900 \
	"$O/thor-panel.dtb" "$O/boot/thor-panel2.img" >/dev/null 2>&1
ls -l "$O/boot/thor-panel2.img"
echo "built thor-panel2.img"