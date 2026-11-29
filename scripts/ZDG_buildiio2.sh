#!/bin/bash
# ZDG: IIO 全量 dump（p159），WD=60；trace 区域用 8 KiB（写两个 block）
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
aarch64-linux-gnu-gcc -nostdlib -static -O2 -fno-stack-protector -fno-builtin \
	-Wall -o /tmp/p159 "$S/init_p159.c" 2>&1 | head -20
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614usb2" "$S/init_p159.c" 60 \
	"$O/thor-nodrm614d.dtb" "$O/boot/thor-iio2.img" >/dev/null 2>&1
ls -l "$O/boot/thor-iio2.img"
echo "built iio2 (p159, WD=60)"