#!/bin/bash
# ZD9: 热/ADC 摸底（p155），WD=60；用交付 DTB（614b，带 framebuffer）
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
aarch64-linux-gnu-gcc -nostdlib -static -O2 -fno-stack-protector -fno-builtin \
	-Wall -o /tmp/p155 "$S/init_p155.c" 2>&1 | head -20
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614usb2" "$S/init_p155.c" 60 \
	"$O/thor-nodrm614c.dtb" "$O/boot/thor-therm.img" >/dev/null 2>&1
ls -l "$O/boot/thor-therm.img"
echo "built therm (p155, WD=60)"