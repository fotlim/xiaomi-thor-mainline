#!/bin/bash
# ZD7: mmap 写 PHY 的 connect 序列（p154），WD=90
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
aarch64-linux-gnu-gcc -nostdlib -static -O2 -fno-stack-protector -fno-builtin \
	-Wall -o /tmp/p154 "$S/init_p154.c" 2>&1 | head -20
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614usb2" "$S/init_p154.c" 90 \
	"$O/thor-nodrm614c.dtb" "$O/boot/thor-phyw.img" >/dev/null 2>&1
ls -l "$O/boot/thor-phyw.img"
echo "built phyw (p154, WD=90)"