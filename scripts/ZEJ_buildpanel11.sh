#!/bin/bash
# ZEJ: 1:1:1 DSC 拓扑版测试镜像（Image-thor-614dsp7 + p172 + panel4 DTB）
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
IMG=${1:-Image-thor-614dsp7}
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/$IMG" "$S/init_p172.c" 1800 \
	"$O/thor-panel4.dtb" "$O/boot/thor-panel11.img" >/dev/null 2>&1
ls -l "$O/boot/thor-panel11.img"
echo "built thor-panel11.img from $IMG"