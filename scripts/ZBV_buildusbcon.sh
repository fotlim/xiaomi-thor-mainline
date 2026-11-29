#!/bin/bash
# ZBV: usb console 镜像（p122），跑在 Image-thor-614usb + thor-usbnr.dtb 上
#   usbnr.dtb = 去掉 hsphy 对 NXP repeater 的 phy 依赖 + PMIC gpio7 gpio-hog 释放复位
#   看门狗 300 s；若没有 UDC / 没有 ttyGS0，init 会自己 sysrq-b 提前回来
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BASE="console=tty0 loglevel=8 ignore_loglevel panic=10 iomem=relaxed"

IMG="$O/boot/Image-thor-614usb"
if [ ! -f "$IMG" ]; then
	echo "缺 $IMG，先跑 ZBT_build614usb.sh"
	exit 1
fi

BOOTARGS="$BASE" bash "$S/E4_build_logdump.sh" \
	"$IMG" "$S/init_p122.c" 300 \
	"$O/thor-usbnr.dtb" "$O/boot/thor-usbcon.img"
echo "built usbcon (p122, WD=300, dtb=thor-usbnr)"