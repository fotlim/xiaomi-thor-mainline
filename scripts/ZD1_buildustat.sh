#!/bin/bash
# ZD1: USB 状态诊断镜像（p150），WD=60
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
aarch64-linux-gnu-gcc -nostdlib -static -O2 -fno-stack-protector -fno-builtin \
	-Wall -o /tmp/p150 "$S/init_p150.c" 2>&1 | head -20
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614usb2" "$S/init_p150.c" 60 \
	"$O/thor-nodrm614c.dtb" "$O/boot/thor-ustat.img" >/dev/null 2>&1
ls -l "$O/boot/thor-ustat.img"
echo "built ustat (p150, WD=60)"