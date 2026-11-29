#!/bin/bash
# ZDB: 屏幕几何+解绑fbcon 的四色带测试（p157），WD=300，hold 240s
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
aarch64-linux-gnu-gcc -nostdlib -static -O2 -fno-stack-protector -fno-builtin \
	-Wall -o /tmp/p157 "$S/init_p157.c" 2>&1 | head -20
BOOTARGS="console=tty0 loglevel=8 ignore_loglevel panic=10 iomem=relaxed" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614" "$S/init_p157.c" 300 \
	"$O/sm8475-xiaomi-thor-614b.dtb" "$O/boot/thor-fbp2.img" >/dev/null 2>&1
ls -l "$O/boot/thor-fbp2.img"
echo "built fbp2 (p157, WD=300)"