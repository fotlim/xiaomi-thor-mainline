#!/bin/bash
# ZBT: 重建 linux-6.14，把 USB / i2c 相关驱动从 =m 变 =y（内置）
#
# 为什么要重编：现在这套 .config（defconfig 风格）里
#   I2C_QCOM_GENI=m        -> i2c5 起不来 -> eUSB2 repeater 不 probe
#   PHY_QCOM_SNPS_EUSB2=m / PHY_QCOM_EUSB2_REPEATER=m / USB_SNPS_FEMTO_V2=m
#   USB_CONFIGFS=m 等      -> 我们的 initramfs 没有 .ko，所以 USB 全线缺席
# 实测能力位图（p121）bits=25 只有 sda + drm + dwc3 驱动注册，/sys/class/udc 是空的。
#
# 目标：Image-thor-614usb。之后用 p121 再问一次，若 /sys/class/udc 非空，
#       就可以用 configfs 搭 gserial，拿到真正的串口 console。
set -o pipefail
SRC=/mnt/f/thor/work/kernels/linux-6.14
TMP=/dev/shm/linux-6.14
OUT=/mnt/f/thor/work/dts-mainline/out

export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-

echo "=== [1/4] 复制到 tmpfs ==="
date
rm -rf "$TMP"
cp -a "$SRC" "$TMP" || exit 1
date
du -sh "$TMP" 2>/dev/null | tail -1
df -h /dev/shm | tail -1

echo "=== [2/4] 改配置 ==="
cd "$TMP" || exit 1
make olddefconfig >/dev/null 2>&1
./scripts/config \
	--enable I2C_QCOM_GENI \
	--enable PHY_QCOM_SNPS_EUSB2 \
	--enable PHY_QCOM_EUSB2_REPEATER \
	--enable PHY_QCOM_USB_SNPS_FEMTO_V2 \
	--enable PHY_QCOM_QMP_USB \
	--enable USB_LIBCOMPOSITE \
	--enable USB_CONFIGFS \
	--enable USB_CONFIGFS_SERIAL \
	--enable USB_CONFIGFS_ACM \
	--enable USB_F_ACM \
	--enable USB_F_SERIAL
make olddefconfig 2>&1 | tail -3
echo "--- 结果 ---"
grep -E '^CONFIG_(I2C_QCOM_GENI|PHY_QCOM_SNPS_EUSB2|PHY_QCOM_EUSB2_REPEATER|PHY_QCOM_USB_SNPS_FEMTO_V2|PHY_QCOM_QMP_USB|USB_LIBCOMPOSITE|USB_CONFIGFS|USB_CONFIGFS_SERIAL|USB_CONFIGFS_ACM|USB_F_ACM|USB_F_SERIAL)=' .config

echo "=== [3/4] 编译 ==="
date
make -j12 Image 2>&1 | tail -25
date

echo "=== [4/4] 产出 ==="
if [ -f "$TMP/arch/arm64/boot/Image" ]; then
	cp -f "$TMP/arch/arm64/boot/Image" "$OUT/boot/Image-thor-614usb"
	ls -l "$OUT/boot/Image-thor-614usb"
	strings "$OUT/boot/Image-thor-614usb" | grep -m1 'Linux version'
	echo BUILD_OK
else
	echo BUILD_FAILED
	exit 1
fi