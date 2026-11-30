#!/bin/bash
# ZC17: 缂傚倷鐒﹂〃蹇涘礂濞戞氨绠斿ù锝堫潐婵粍銇勯弮鍌氬付闁轰礁鐖奸弻鈥愁吋閸涱喖鏆堥梺璇插瘨閸ㄤ即顢氬▎鎾村仏閻庨潧鎽滈ˇ鈺呮⒑?ZC11 闂備胶纭堕弲鐐测枍閿濆鈧線宕ㄩ閿灃婵犵數濮寸换鎺旂矆?#   闂備礁鎼崐鐟邦熆濮椻偓璺柛鎰靛枟閺咁剚鎱ㄥ┑鍡樼OM_SPMI_ADC_TM5=y闂備焦瀵х粙鎴濐焽婵傜-tm 缂備胶铏庨崣搴ㄥ礂濞戞ǚ鏋庨柕蹇嬪€栭埛鎾绘煕椤愶絿濡囬柛瀣崌閹虫牠鍩￠崒婊愮礃婵犵數鍋炲娆擃敄閹寸姵顫曟繝鏇狀煯ermal zone 闂佽崵鍠愬ú鎴︽嚄閸洖鏋侀柕鍫濐槹閺?#         QCOM_SPMI_TEMP_ALARM=y闂備焦瀵х粙鎴濓耿椤彂C die 婵犵數鍋為幐鎾疾濞戞埃鍋撶憴鍕枙鐎规洏鍔嶇换婵嬪椽娴ｇ韦闂?#         SENSORS_IIO_HWMON=y闂備焦瀵х粙鎴濓耿濞ｆ瓌 闂傚倷绶￠崑鍛暆閸涘﹦顩查柛鎾楀嫬鐨?hwmon 闂備礁鎼Λ娆撳箰閸愯鑰块柛顐ｆ礃閺?#         QCOM_LLCC=y闂備焦瀵х粙鎴︽偋婵犲偊鑰挎い鏍ㄧ矌濡垳鎲歌箛鏇燁潟闁挎棃鏁崑鎾斥槈濞呰櫕鍨归弫顕€宕奸弴鐐殿槴闁荤姾娅ｉ崕銈夋偟閵堝鐓?set -o pipefail
SRC=/mnt/f/thor/work/kernels/linux-6.14
TMP=/dev/shm/linux-6.14
OUT=/mnt/f/thor/work/dts-mainline/out

export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-

echo "=== [1/4] 濠电姰鍨煎▔娑氱矓閹绢喖鏄ユ俊銈呮噹缁€?tmpfs ==="
date
rm -rf "$TMP"
cp -a "$SRC" "$TMP" || exit 1
date

echo "=== [2/4] 闂備浇銆€閸嬫挾鎲搁悧鍫濈瑨閻㈩垰纾槐?==="
cd "$TMP" || exit 1
make olddefconfig >/dev/null 2>&1
./scripts/config --enable I2C_QCOM_GENI --enable PHY_QCOM_SNPS_EUSB2 --enable PHY_QCOM_EUSB2_REPEATER --enable PHY_QCOM_I2C_EUSB2_REPEATER --enable PHY_QCOM_USB_SNPS_FEMTO_V2 --enable PHY_QCOM_QMP_USB --enable USB_LIBCOMPOSITE --enable USB_CONFIGFS --enable USB_CONFIGFS_SERIAL --enable USB_CONFIGFS_ACM --enable USB_F_ACM --enable USB_F_SERIAL --enable QCOM_TSENS --enable QCOM_SPMI_ADC_TM5 --enable QCOM_SPMI_TEMP_ALARM --enable SENSORS_IIO_HWMON --enable QCOM_LLCC --enable DRM_MSM --enable DRM_MSM_DSI --enable DRM_MSM_DSI_7NM_PHY --enable DRM_FBDEV_EMULATION --enable DRM_PANEL_XIAOMI_L138 --enable SM_DISPCC_8450 --enable SM_GPUCC_8450 --enable BACKLIGHT_CLASS_DEVICE
make olddefconfig 2>&1 | tail -3
echo "--- 缂傚倸鍊烽悞锕傚箰婵犳碍鍊?---"
grep -E '^CONFIG_(I2C_QCOM_GENI|PHY_QCOM_SNPS_EUSB2|PHY_QCOM_EUSB2_REPEATER|PHY_QCOM_I2C_EUSB2_REPEATER|USB_CONFIGFS_ACM|QCOM_TSENS|QCOM_SPMI_ADC_TM5|QCOM_SPMI_TEMP_ALARM|SENSORS_IIO_HWMON|QCOM_LLCC)=' .config

echo "=== [3/4] 缂傚倸鍊搁崐褰掓偋閻愮儤鍎?==="
date
make -j12 Image 2>&1 | tail -25
date

echo "=== [4/4] 濠电偛鐡ㄧ猾鍌炲礃閵婏妇妲?==="
if [ -f "$TMP/arch/arm64/boot/Image" ]; then
	cp -f "$TMP/arch/arm64/boot/Image" "$OUT/boot/Image-thor-614dsp3"
	ls -l "$OUT/boot/Image-thor-614dsp3"
	echo BUILD_OK
else
	echo BUILD_FAILED
	exit 1
fi
