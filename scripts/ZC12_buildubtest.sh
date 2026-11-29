#!/bin/bash
# ZC12: 新内核（含 NXP repeater 驱动）的两个测试镜像
#   klog4   : 取完整日志，看 USB 链路到底通没通
#   usbcon2 : gadget 串口 console（PC 上应该出现 COMx）
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
IMG="$O/boot/Image-thor-614usb2"

if [ ! -f "$IMG" ]; then
	echo "缺 $IMG —— 先等 ZC11 编完"
	exit 1
fi

echo "=== nodrm 变体（新 614b 去掉 framebuffer）==="
python3 "$S/dtb_variant.py" "$O/sm8475-xiaomi-thor-614b.dtb" "$O/thor-nodrm614c.dtb" \
	--drop /chosen/framebuffer@b8000000 >/dev/null
dtc -I dtb -O dts "$O/thor-nodrm614c.dtb" 2>/dev/null | grep -c 'simple-framebuffer' || true

echo "=== klog4 ==="
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$IMG" "$S/init_p130.c" 90 \
	"$O/thor-nodrm614c.dtb" "$O/boot/thor-klog4.img" >/dev/null 2>&1
ls -l "$O/boot/thor-klog4.img"

echo "=== usbcon2 ==="
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$IMG" "$S/init_p122.c" 300 \
	"$O/thor-nodrm614c.dtb" "$O/boot/thor-usbcon2.img" >/dev/null 2>&1
ls -l "$O/boot/thor-usbcon2.img"
echo "built klog4 usbcon2"