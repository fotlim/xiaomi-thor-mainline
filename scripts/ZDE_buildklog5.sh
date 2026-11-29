#!/bin/bash
# ZDE: 用新 DTB(含 ADC) 打一版纯日志镜像（p130，18 s 落盘），确认 adc5 报错消失
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614usb2" "$S/init_p130.c" 90 \
	"$O/thor-nodrm614d.dtb" "$O/boot/thor-klog5.img" >/dev/null 2>&1
ls -l "$O/boot/thor-klog5.img"
echo "built klog5 (p130 + adc dtb)"