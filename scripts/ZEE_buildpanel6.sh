#!/bin/bash
# ZEE: DSC 修好后的面板测试镜像（Image-thor-614dsp3 + p171 + thor-panel4.dtb）
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614dsp3" "$S/init_p171.c" 3600 \
	"$O/thor-panel4.dtb" "$O/boot/thor-panel6.img" >/dev/null 2>&1
ls -l "$O/boot/thor-panel6.img"
echo built