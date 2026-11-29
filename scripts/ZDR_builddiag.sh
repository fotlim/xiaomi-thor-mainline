#!/bin/bash
# ZDR: 带 printk 诊断命令的 console 镜像（p161），WD=900
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
aarch64-linux-gnu-gcc -nostdlib -static -O2 -fno-stack-protector -fno-builtin \
	-Wall -o /tmp/p161 "$S/init_p161.c" 2>&1 | head -20
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614usb2" "$S/init_p161.c" 900 \
	"$O/sm8475-xiaomi-thor-614b.dtb" "$O/boot/thor-diag.img" >/dev/null 2>&1
ls -l "$O/boot/thor-diag.img"
echo "built diag (p161, WD=900)"