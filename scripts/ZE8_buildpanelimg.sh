#!/bin/bash
# ZE8: 面板测试镜像（Image-thor-614pnl + p169 console + thor-panel.dtb）
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
if [ ! -f "$O/boot/Image-thor-614pnl" ]; then
	echo "还没有 Image-thor-614pnl，等内核编完"
	exit 1
fi
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614pnl" "$S/init_p169.c" 900 \
	"$O/thor-panel.dtb" "$O/boot/thor-panel.img" >/dev/null 2>&1
ls -l "$O/boot/thor-panel.img"
echo "built thor-panel.img"