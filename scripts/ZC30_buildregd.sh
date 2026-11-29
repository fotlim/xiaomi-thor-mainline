#!/bin/bash
# ZC30: dwc3 regdump 探针（p145），WD=60
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
aarch64-linux-gnu-gcc -nostdlib -static -O2 -fno-stack-protector -fno-builtin \
	-Wall -o /tmp/p145 "$S/init_p145.c" 2>&1 | head -20
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614usb2" "$S/init_p145.c" 60 \
	"$O/thor-nodrm614c.dtb" "$O/boot/thor-regd.img" >/dev/null 2>&1
ls -l "$O/boot/thor-regd.img"
echo "built regd (p145, WD=60)"