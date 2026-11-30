#!/bin/bash
# ZC15: 缂佹鍏涚粭浣规姜椤旂厧鏁堕柡宥呮啞閻庮垰顕欓悮瀵哥闁?ZC11 闁糕晞娅ｉ、鍛▔婵犲繒绀?#   闁哄倹婢橀·鍐晬濮濆湑OM_SPMI_ADC_TM5=y闁挎稑娼奷c-tm 缁绢収鍏涘▎銏ゆ⒓閸績鍋撻懖鈺傜＇婵炴潙顑戠槐婕穐ermal zone 閻熸洑鑳堕弫銈夋晬?#         QCOM_SPMI_TEMP_ALARM=y闁挎稑婀IC die 婵炴挴鏅涚€规娊宕ㄦ繝鍜佸妳闁?#         SENSORS_IIO_HWMON=y闁挎稑婀淚O 闂侇偅宀告禍鍓ф導?hwmon 闁哄棙鎸冲﹢鍫曟晬?#         QCOM_LLCC=y闁挎稑鐗婂﹢顖滅棯瑜忕槐锔锯偓娑櫳戠敮鍫曞礆鐠虹儤鐝ら柨?set -o pipefail
SRC=/mnt/f/thor/work/kernels/linux-6.14
TMP=/dev/shm/linux-6.14
OUT=/mnt/f/thor/work/dts-mainline/out

export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-

echo "=== [1/4] 濠㈣泛绉撮崺妤呭礆?tmpfs ==="
date
rm -rf "$TMP"
cp -a "$SRC" "$TMP" || exit 1
date

echo "=== [2/4] 闁衡偓瑜版帒甯崇紓?==="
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
	--enable SM_DISPCC_8450
	--enable SM_GPUCC_8450
	--enable BACKLIGHT_CLASS_DEVICE
make olddefconfig 2>&1 | tail -3
echo "--- 缂備焦鎸婚悘?---"
grep -E '^CONFIG_(I2C_QCOM_GENI|PHY_QCOM_SNPS_EUSB2|PHY_QCOM_EUSB2_REPEATER|PHY_QCOM_I2C_EUSB2_REPEATER|USB_CONFIGFS_ACM|QCOM_TSENS|QCOM_SPMI_ADC_TM5|QCOM_SPMI_TEMP_ALARM|SENSORS_IIO_HWMON|QCOM_LLCC)=' .config

echo "=== [3/4] 缂傚倹鐗為惁?==="
date
make -j12 Image 2>&1 | tail -25
date

echo "=== [4/4] 濞存籂鍐ㄦ瘔 ==="
if [ -f "$TMP/arch/arm64/boot/Image" ]; then
	cp -f "$TMP/arch/arm64/boot/Image" "$OUT/boot/Image-thor-614dsp"
	ls -l "$OUT/boot/Image-thor-614dsp"
	echo BUILD_OK
else
	echo BUILD_FAILED
	exit 1
fi