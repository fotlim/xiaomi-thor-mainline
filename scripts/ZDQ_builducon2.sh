#!/bin/bash
# ZDQ: 用**交付 DTB**（含 ADC + reset 极性修复）验证 USB console
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
# 交付 DTB 带 framebuffer 节点；console 不需要，但 printk 会早停（已知）
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614usb2" "$S/init_p143.c" 300 \
	"$O/sm8475-xiaomi-thor-614b.dtb" "$O/boot/thor-ucon2.img" >/dev/null 2>&1
ls -l "$O/boot/thor-ucon2.img"
echo "built ucon2 (delivery DTB)"