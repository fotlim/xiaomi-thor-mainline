#!/bin/bash
# ZC16: 缂備焦顨忛崗娑氱箔娴ｈ濮滄い鏃傚帶閺佸爼鏌″鍛暈闁诲寒鍨伴娆撴偖鐎靛摜顦╅梺?ZC11 闂佺硶鏅炲▍锝夈€侀崨顔锯枖濠电姴绻掔粈?#   闂佸搫鍊瑰姗€路閸愵喗鏅慨婵嗘箲OM_SPMI_ADC_TM5=y闂佹寧绋戝濂穋-tm 缂佺虎鍙庨崗娑樷枎閵忋倖鈷撻柛顐ｇ妇閸嬫捇鎳栭埡鍌滐紘濠电偞娼欓鎴犳濠曠ermal zone 闁荤喐娲戦懗鍫曞极閵堝鏅?#         QCOM_SPMI_TEMP_ALARM=y闂佹寧绋戝﹢顪揑C die 濠电偞鎸撮弲娑氣偓瑙勫▕瀹曘劍绻濋崪浣稿Τ闂?#         SENSORS_IIO_HWMON=y闂佹寧绋戝﹢娣歄 闂備緡鍋呭畝鍛婄閸撗勫皫?hwmon 闂佸搫妫欓幐鍐诧耿閸洘鏅?#         QCOM_LLCC=y闂佹寧绋戦悧濠傦耿椤栨粎妫憸蹇曟閿旈敮鍋撳☉娅虫垹鏁崼鏇炵閻犺櫣鍎ら悵銈夋煥?set -o pipefail
SRC=/mnt/f/thor/work/kernels/linux-6.14
TMP=/dev/shm/linux-6.14
OUT=/mnt/f/thor/work/dts-mainline/out

export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-

echo "=== [1/4] 婵犮垼娉涚粔鎾春濡ゅ懎绀?tmpfs ==="
date
rm -rf "$TMP"
cp -a "$SRC" "$TMP" || exit 1
date

echo "=== [2/4] 闂佽　鍋撶憸鐗堝笒鐢磭绱?==="
cd "$TMP" || exit 1
make olddefconfig >/dev/null 2>&1
./scripts/config --enable I2C_QCOM_GENI --enable PHY_QCOM_SNPS_EUSB2 --enable PHY_QCOM_EUSB2_REPEATER --enable PHY_QCOM_I2C_EUSB2_REPEATER --enable PHY_QCOM_USB_SNPS_FEMTO_V2 --enable PHY_QCOM_QMP_USB --enable USB_LIBCOMPOSITE --enable USB_CONFIGFS --enable USB_CONFIGFS_SERIAL --enable USB_CONFIGFS_ACM --enable USB_F_ACM --enable USB_F_SERIAL --enable QCOM_TSENS --enable QCOM_SPMI_ADC_TM5 --enable QCOM_SPMI_TEMP_ALARM --enable SENSORS_IIO_HWMON --enable QCOM_LLCC --enable DRM_MSM --enable DRM_MSM_DSI --enable DRM_MSM_DSI_7NM_PHY --enable DRM_FBDEV_EMULATION --enable DRM_PANEL_XIAOMI_L138 --enable SM_DISPCC_8450 --enable SM_GPUCC_8450 --enable BACKLIGHT_CLASS_DEVICE
make olddefconfig 2>&1 | tail -3
echo "--- 缂傚倷鐒﹂幐濠氭倶?---"
grep -E '^CONFIG_(I2C_QCOM_GENI|PHY_QCOM_SNPS_EUSB2|PHY_QCOM_EUSB2_REPEATER|PHY_QCOM_I2C_EUSB2_REPEATER|USB_CONFIGFS_ACM|QCOM_TSENS|QCOM_SPMI_ADC_TM5|QCOM_SPMI_TEMP_ALARM|SENSORS_IIO_HWMON|QCOM_LLCC)=' .config

echo "=== [3/4] 缂傚倸鍊归悧鐐烘儊?==="
date
make -j12 Image 2>&1 | tail -25
date

echo "=== [4/4] 婵炲瓨绫傞崘銊︾様 ==="
if [ -f "$TMP/arch/arm64/boot/Image" ]; then
	cp -f "$TMP/arch/arm64/boot/Image" "$OUT/boot/Image-thor-614dsp2"
	ls -l "$OUT/boot/Image-thor-614dsp2"
	echo BUILD_OK
else
	echo BUILD_FAILED
	exit 1
fi
