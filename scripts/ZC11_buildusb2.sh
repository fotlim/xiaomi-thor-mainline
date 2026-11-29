#!/bin/bash
# ZC11: 第二轮内核构建
#   新增：PHY_QCOM_I2C_EUSB2_REPEATER=y（赶走了 sm8450-mainline 的 NXP repeater 驱动）
#   顺带：QCOM_TSENS=y（温度传感器，后面做 thermal zone 要用）
#   继续保留上一轮的 USB / i2c 内置化设置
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

echo "=== [2/4] 改配置 ==="
cd "$TMP" || exit 1
make olddefconfig >/dev/null 2>&1
./scripts/config \
	--enable I2C_QCOM_GENI \
	--enable PHY_QCOM_SNPS_EUSB2 \
	--enable PHY_QCOM_EUSB2_REPEATER \
	--enable PHY_QCOM_I2C_EUSB2_REPEATER \
	--enable PHY_QCOM_USB_SNPS_FEMTO_V2 \
	--enable PHY_QCOM_QMP_USB \
	--enable USB_LIBCOMPOSITE \
	--enable USB_CONFIGFS \
	--enable USB_CONFIGFS_SERIAL \
	--enable USB_CONFIGFS_ACM \
	--enable USB_F_ACM \
	--enable USB_F_SERIAL \
	--enable QCOM_TSENS
make olddefconfig 2>&1 | tail -3
echo "--- 结果 ---"
grep -E '^CONFIG_(I2C_QCOM_GENI|PHY_QCOM_SNPS_EUSB2|PHY_QCOM_EUSB2_REPEATER|PHY_QCOM_I2C_EUSB2_REPEATER|PHY_QCOM_USB_SNPS_FEMTO_V2|PHY_QCOM_QMP_USB|USB_LIBCOMPOSITE|USB_CONFIGFS|USB_CONFIGFS_SERIAL|USB_CONFIGFS_ACM|USB_F_ACM|USB_F_SERIAL|QCOM_TSENS)=' .config

echo "=== [3/4] 编译 ==="
date
make -j12 Image 2>&1 | tail -25
date

echo "=== [4/4] 产出 ==="
if [ -f "$TMP/arch/arm64/boot/Image" ]; then
	cp -f "$TMP/arch/arm64/boot/Image" "$OUT/boot/Image-thor-614usb2"
	ls -l "$OUT/boot/Image-thor-614usb2"
	echo BUILD_OK
else
	echo BUILD_FAILED
	exit 1
fi