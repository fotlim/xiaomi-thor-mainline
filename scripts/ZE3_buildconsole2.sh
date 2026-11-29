#!/bin/bash
# ZE3: 行式 console（p168），WD=900
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614tm" "$S/init_p168.c" 900 \
	"$O/sm8475-xiaomi-thor-614b.dtb" "$O/boot/thor-console2.img" >/dev/null 2>&1
ls -l "$O/boot/thor-console2.img"
echo built