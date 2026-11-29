#!/bin/bash
# ZDH: 日志通道回归测试：ADC DTB + 不带 log_buf_len（用默认 128 KiB ring）
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614usb2" "$S/init_p130.c" 90 \
	"$O/thor-nodrm614d.dtb" "$O/boot/thor-klog6.img" >/dev/null 2>&1
ls -l "$O/boot/thor-klog6.img"
echo "built klog6 (no log_buf_len)"