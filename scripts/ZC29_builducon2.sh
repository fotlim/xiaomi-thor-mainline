#!/bin/bash
# ZC28: USB console 探针（p143，带 soft_connect 强制连接），WD=300
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
aarch64-linux-gnu-gcc -nostdlib -static -O2 -fno-stack-protector -fno-builtin \
	-Wall -o /tmp/p144 "$S/init_p144.c" 2>&1 | head -20
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614usb2" "$S/init_p144.c" 300 \
	"$O/thor-nodrm614c.dtb" "$O/boot/thor-ucon2.img" >/dev/null 2>&1
ls -l "$O/boot/thor-ucon2.img"
echo "built ucon2 (p144, WD=300)"