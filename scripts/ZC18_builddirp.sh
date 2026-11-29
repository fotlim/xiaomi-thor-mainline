#!/bin/bash
# ZC18: 目录/UDC 诊断（p135），WD=60
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
aarch64-linux-gnu-gcc -nostdlib -static -O2 -fno-stack-protector -fno-builtin \
	-Wall -o /tmp/p135 "$S/init_p135.c" 2>&1 | head -10
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614usb2" "$S/init_p135.c" 60 \
	"$O/thor-nodrm614c.dtb" "$O/boot/thor-dirp.img" >/dev/null 2>&1
ls -l "$O/boot/thor-dirp.img"
echo "built dirp (p135, WD=60)"