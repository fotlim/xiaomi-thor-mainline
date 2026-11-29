#!/bin/bash
# ZC24: 最小 mkdirat 验证（p140），WD=40
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
aarch64-linux-gnu-gcc -nostdlib -static -O2 -fno-stack-protector -fno-builtin \
	-Wall -o /tmp/p140 "$S/init_p140.c" 2>&1 | head -10
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614usb2" "$S/init_p140.c" 40 \
	"$O/thor-nodrm614c.dtb" "$O/boot/thor-g140.img"
echo "built g140 (p140, WD=40)"