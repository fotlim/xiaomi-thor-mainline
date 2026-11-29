#!/bin/bash
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614drm" "$S/init_p169.c" 900 \
	"$O/thor-drm.dtb" "$O/boot/thor-drm3.img" >/dev/null 2>&1
ls -l "$O/boot/thor-drm3.img"
echo built