#!/bin/bash
# ZC25: p141 —— p140 基础上加 gadget 建站，逐步落盘。WD=120
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
aarch64-linux-gnu-gcc -nostdlib -static -O2 -fno-stack-protector -fno-builtin \
	-Wall -o /tmp/p141 "$S/init_p141.c" 2>&1 | head -10
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614usb2" "$S/init_p141.c" 120 \
	"$O/thor-nodrm614c.dtb" "$O/boot/thor-g141.img" >/dev/null 2>&1
ls -l "$O/boot/thor-g141.img"
echo "built g141 (p141, WD=120)"