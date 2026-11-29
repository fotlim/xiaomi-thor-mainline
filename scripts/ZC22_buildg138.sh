#!/bin/bash
# ZC22: 修好 mkdirat 之后的 gadget 探针（p138），WD=180（保持活着好让主机枚举）
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
aarch64-linux-gnu-gcc -nostdlib -static -O2 -fno-stack-protector -fno-builtin \
	-Wall -o /tmp/p138 "$S/init_p138.c" 2>&1 | head -10
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614usb2" "$S/init_p138.c" 180 \
	"$O/thor-nodrm614c.dtb" "$O/boot/thor-g138.img" >/dev/null 2>&1
ls -l "$O/boot/thor-g138.img"
echo "built g138 (p138, WD=180)"