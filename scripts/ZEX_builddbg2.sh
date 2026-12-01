#!/bin/bash
# ZEX: dbg2 镜像（Image-thor-614dbg2 + p178 + panel6 DTB）
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614dbg2" "$S/init_p178.c" 3600 \
	"$O/thor-panel6.dtb" "$O/boot/thor-dbg2.img" >/dev/null 2>&1
ls -l "$O/boot/thor-dbg2.img"
echo built