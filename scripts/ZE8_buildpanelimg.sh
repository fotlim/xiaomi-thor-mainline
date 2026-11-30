#!/bin/bash
# ZE8: 面板测试镜像（默认 Image-thor-614dsp，可用第一个参数换内核）
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
IMG=${1:-Image-thor-614dsp2}
if [ ! -f "$O/boot/$IMG" ]; then
	echo "没有 $O/boot/$IMG，等内核编完"
	exit 1
fi
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/$IMG" "$S/init_p169.c" 900 \
	"$O/thor-panel.dtb" "$O/boot/thor-panel.img" >/dev/null 2>&1
ls -l "$O/boot/thor-panel.img"
echo "built thor-panel.img from $IMG"