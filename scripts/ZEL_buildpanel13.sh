#!/bin/bash
# ZEL: fbmap 版 console（p173）+ dsp8 + panel4 DTB
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614dsp8" "$S/init_p173.c" 3600 \
	"$O/thor-panel4.dtb" "$O/boot/thor-panel13.img" >/dev/null 2>&1
ls -l "$O/boot/thor-panel13.img"
echo built