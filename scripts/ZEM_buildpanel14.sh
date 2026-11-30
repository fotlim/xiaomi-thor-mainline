#!/bin/bash
# ZEM: 8bpc + 720x25 版测试镜像（Image-thor-614dsp9 + p173 + panel4 DTB）
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614dsp9" "$S/init_p173.c" 3600 \
	"$O/thor-panel4.dtb" "$O/boot/thor-panel14.img" >/dev/null 2>&1
ls -l "$O/boot/thor-panel14.img"
echo built