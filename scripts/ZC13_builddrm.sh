#!/bin/bash
# ZC13: 绗笁杞唴鏍告瀯寤猴紙鍦?ZC11 鍩虹涓婏級
#   鏂板锛歈COM_SPMI_ADC_TM5=y锛坅dc-tm 纭欢闃堝€肩洃娴嬶紝thermal zone 瑕佺敤锛?#         QCOM_SPMI_TEMP_ALARM=y锛圥MIC die 娓╁害鍛婅锛?#         SENSORS_IIO_HWMON=y锛圛IO 閫氶亾璧?hwmon 鏆撮湶锛?#         QCOM_LLCC=y锛堟湯绾х紦瀛樻帶鍒跺櫒锛?set -o pipefail
SRC=/mnt/f/thor/work/kernels/linux-6.14
TMP=/dev/shm/linux-6.14
OUT=/mnt/f/thor/work/dts-mainline/out

export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-

echo "=== [1/4] 澶嶅埗鍒?tmpfs ==="
date
rm -rf "$TMP"
cp -a "$SRC" "$TMP" || exit 1
date

echo "=== [2/4] 鏀归厤缃?==="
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
	--enable DRM_MSM
	--enable DRM_MSM_DSI
	--enable DRM_MSM_DSI_7NM_PHY
	--enable DRM_FBDEV_EMULATION
	--enable BACKLIGHT_CLASS_DEVICE
make olddefconfig 2>&1 | tail -3
echo "--- 缁撴灉 ---"
grep -E '^CONFIG_(I2C_QCOM_GENI|PHY_QCOM_SNPS_EUSB2|PHY_QCOM_EUSB2_REPEATER|PHY_QCOM_I2C_EUSB2_REPEATER|USB_CONFIGFS_ACM|QCOM_TSENS|QCOM_SPMI_ADC_TM5|QCOM_SPMI_TEMP_ALARM|SENSORS_IIO_HWMON|QCOM_LLCC)=' .config

echo "=== [3/4] 缂栬瘧 ==="
date
make -j12 Image 2>&1 | tail -25
date

echo "=== [4/4] 浜у嚭 ==="
if [ -f "$TMP/arch/arm64/boot/Image" ]; then
	cp -f "$TMP/arch/arm64/boot/Image" "$OUT/boot/Image-thor-614drm"
	ls -l "$OUT/boot/Image-thor-614drm"
	echo BUILD_OK
else
	echo BUILD_FAILED
	exit 1
fi