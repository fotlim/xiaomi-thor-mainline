#!/bin/bash
# ZE2: f 命令诊断镜像（p167）
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614usb2" "$S/init_p167.c" 900 \
	"$O/sm8475-xiaomi-thor-614b.dtb" "$O/boot/thor-x3.img" >/dev/null 2>&1
ls -l "$O/boot/thor-x3.img"
echo built