#!/bin/bash
# ZED: 长窗口版（WD=3600）+ p171 + panel4 DTB，用来给用户看屏幕
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614dsp2" "$S/init_p171.c" 3600 \
	"$O/thor-panel4.dtb" "$O/boot/thor-panel-long.img" >/dev/null 2>&1
ls -l "$O/boot/thor-panel-long.img"
echo built