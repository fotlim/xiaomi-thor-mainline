#!/bin/bash
# ZET: p177（分页 ramlog）镜像
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614ram2" "$S/init_p177.c" 3600 \
	"$O/thor-panel6.dtb" "$O/boot/thor-ramlog3.img" >/dev/null 2>&1
ls -l "$O/boot/thor-ramlog3.img"
echo built