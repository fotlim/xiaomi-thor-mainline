#!/bin/bash
# ZDL: PHY-first 顺序测试（p160），WD=120
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
aarch64-linux-gnu-gcc -nostdlib -static -O2 -fno-stack-protector -fno-builtin \
	-Wall -o /tmp/p160 "$S/init_p160.c" 2>&1 | head -20
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614usb2" "$S/init_p160.c" 120 \
	"$O/thor-nodrm614c.dtb" "$O/boot/thor-phyf.img" >/dev/null 2>&1
ls -l "$O/boot/thor-phyf.img"
echo "built phyf (p160, WD=120)"