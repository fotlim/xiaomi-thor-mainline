#!/bin/bash
# ZEP: ramtext 版 console（p174）+ dsp10 + panel5 DTB
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614dsp10" "$S/init_p174.c" 3600 \
	"$O/thor-panel5.dtb" "$O/boot/thor-panel17.img" >/dev/null 2>&1
ls -l "$O/boot/thor-panel17.img"
echo built