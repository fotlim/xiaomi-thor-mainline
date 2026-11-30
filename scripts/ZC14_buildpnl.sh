#!/bin/bash
# ZC14: 缁楊兛绗佹潪顔煎敶閺嶅憡鐎鐚寸礄閸?ZC11 閸╄櫣顢呮稉濠忕礆
#   閺傛澘顤冮敍姝圕OM_SPMI_ADC_TM5=y閿涘潊dc-tm 绾兛娆㈤梼鍫濃偓鑲╂磧濞村绱漷hermal zone 鐟曚胶鏁ら敍?#         QCOM_SPMI_TEMP_ALARM=y閿涘湧MIC die 濞撯晛瀹抽崨濠咁劅閿?#         SENSORS_IIO_HWMON=y閿涘湜IO 闁岸浜剧挧?hwmon 閺嗘挳婀堕敍?#         QCOM_LLCC=y閿涘牊婀痪褏绱︾€涙ɑ甯堕崚璺烘珤閿?set -o pipefail
SRC=/mnt/f/thor/work/kernels/linux-6.14
TMP=/dev/shm/linux-6.14
OUT=/mnt/f/thor/work/dts-mainline/out

export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-

echo "=== [1/4] 婢跺秴鍩楅崚?tmpfs ==="
date
rm -rf "$TMP"
cp -a "$SRC" "$TMP" || exit 1
date

echo "=== [2/4] 閺€褰掑帳缂?==="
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
	--enable DRM_PANEL_XIAOMI_L138
	--enable BACKLIGHT_CLASS_DEVICE
make olddefconfig 2>&1 | tail -3
echo "--- 缂佹挻鐏?---"
grep -E '^CONFIG_(I2C_QCOM_GENI|PHY_QCOM_SNPS_EUSB2|PHY_QCOM_EUSB2_REPEATER|PHY_QCOM_I2C_EUSB2_REPEATER|USB_CONFIGFS_ACM|QCOM_TSENS|QCOM_SPMI_ADC_TM5|QCOM_SPMI_TEMP_ALARM|SENSORS_IIO_HWMON|QCOM_LLCC)=' .config

echo "=== [3/4] 缂傛牞鐦?==="
date
make -j12 Image 2>&1 | tail -25
date

echo "=== [4/4] 娴溠冨毉 ==="
if [ -f "$TMP/arch/arm64/boot/Image" ]; then
	cp -f "$TMP/arch/arm64/boot/Image" "$OUT/boot/Image-thor-614pnl"
	ls -l "$OUT/boot/Image-thor-614pnl"
	echo BUILD_OK
else
	echo BUILD_FAILED
	exit 1
fi