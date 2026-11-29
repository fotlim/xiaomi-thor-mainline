#!/bin/bash
# ZE1: IIO/ADC 危险序列探针（p166），改用 Image-thor-614tm（adc-tm 已启用）
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614tm" "$S/init_p166.c" 900 \
	"$O/sm8475-xiaomi-thor-614b.dtb" "$O/boot/thor-x2.img" >/dev/null 2>&1
ls -l "$O/boot/thor-x2.img"
echo built