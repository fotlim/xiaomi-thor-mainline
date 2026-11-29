#!/bin/bash
# ZDA: 屏幕四色块测试（p156），WD=300；用交付 DTB（有 framebuffer）+ console=tty0
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
aarch64-linux-gnu-gcc -nostdlib -static -O2 -fno-stack-protector -fno-builtin \
	-Wall -o /tmp/p156 "$S/init_p156.c" 2>&1 | head -20
BOOTARGS="console=tty0 loglevel=8 ignore_loglevel panic=10 iomem=relaxed" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614" "$S/init_p156.c" 300 \
	"$O/sm8475-xiaomi-thor-614b.dtb" "$O/boot/thor-fbp.img" >/dev/null 2>&1
ls -l "$O/boot/thor-fbp.img"
echo "built fbp (p156, WD=300, delivery dtb)"