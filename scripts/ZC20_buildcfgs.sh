#!/bin/bash
# ZC20: configfs 诊断（p137），WD=60
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
aarch64-linux-gnu-gcc -nostdlib -static -O2 -fno-stack-protector -fno-builtin \
	-Wall -o /tmp/p137 "$S/init_p137.c" 2>&1 | head -10
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614usb2" "$S/init_p137.c" 60 \
	"$O/thor-nodrm614c.dtb" "$O/boot/thor-cfgs.img" >/dev/null 2>&1
ls -l "$O/boot/thor-cfgs.img"
echo "built cfgs (p137, WD=60)"