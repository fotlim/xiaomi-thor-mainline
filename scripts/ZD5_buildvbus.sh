#!/bin/bash
# ZD5: PHY VBUS connect 探针（p152），WD=120
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
aarch64-linux-gnu-gcc -nostdlib -static -O2 -fno-stack-protector -fno-builtin \
	-Wall -o /tmp/p152 "$S/init_p152.c" 2>&1 | head -20
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614usb2" "$S/init_p152.c" 120 \
	"$O/thor-nodrm614c.dtb" "$O/boot/thor-vbus.img" >/dev/null 2>&1
ls -l "$O/boot/thor-vbus.img"
echo "built vbus (p152, WD=120)"