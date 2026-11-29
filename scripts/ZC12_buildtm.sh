#!/bin/bash
# ZC12: 第三轮内核构建（在 ZC11 基础上）
#   新增：QCOM_SPMI_ADC_TM5=y（adc-tm 硬件阈值监测，thermal zone 要用）
#         QCOM_SPMI_TEMP_ALARM=y（PMIC die 温度告警）
#         SENSORS_IIO_HWMON=y（IIO 通道走 hwmon 暴露）
#         QCOM_LLCC=y（末级缓存控制器）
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
	--enable QCOM_TSENS \
	--enable QCOM_SPMI_ADC_TM5 \
	--enable QCOM_SPMI_TEMP_ALARM \
	--enable SENSORS_IIO_HWMON \
	--enable QCOM_LLCC
make olddefconfig 2>&1 | tail -3
echo "--- 结果 ---"
grep -E '^CONFIG_(I2C_QCOM_GENI|PHY_QCOM_SNPS_EUSB2|PHY_QCOM_EUSB2_REPEATER|PHY_QCOM_I2C_EUSB2_REPEATER|USB_CONFIGFS_ACM|QCOM_TSENS|QCOM_SPMI_ADC_TM5|QCOM_SPMI_TEMP_ALARM|SENSORS_IIO_HWMON|QCOM_LLCC)=' .config

echo "=== [3/4] 编译 ==="
date
make -j12 Image 2>&1 | tail -25
date

echo "=== [4/4] 产出 ==="
if [ -f "$TMP/arch/arm64/boot/Image" ]; then
	cp -f "$TMP/arch/arm64/boot/Image" "$OUT/boot/Image-thor-614tm"
	ls -l "$OUT/boot/Image-thor-614tm"
	echo BUILD_OK
else
	echo BUILD_FAILED
	exit 1
fi