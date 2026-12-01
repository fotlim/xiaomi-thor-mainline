#!/bin/bash
# ZEV: 打开 DRM 调试日志 + ramcon，抓 DSI/DPU 的详细过程
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M drm.debug=0x1ff" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614ram2" "$S/init_p178.c" 3600 \
	"$O/thor-panel6.dtb" "$O/boot/thor-drmdbg.img" >/dev/null 2>&1
ls -l "$O/boot/thor-drmdbg.img"
echo built