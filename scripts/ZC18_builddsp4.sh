#!/bin/bash
# ZC18: 缂傚倸鍊烽悞锕傘€冭箛娑樼婵炴垶姘ㄧ粻鏂棵归敐鍫綈濠殿喗绮嶉妵鍕籍閸屾艾浠橀梺杞扮閻栧ジ寮婚垾鎰佸悑闁告侗鍠栭弳鍫ユ⒑鐠囨彃鐦ㄩ柛銊ゅ嵆椤㈡艾鈻庨幘鏉戜粡闁诲酣娼ч幗婊埶囬埡鍛拺?ZC11 闂傚倷鑳剁涵鍫曞疾閻愭祴鏋嶉柨婵嗩槶閳ь兛绶氬畷銊╊敊闁款垱鐏冨┑鐘垫暩婵鎹㈤幒鏃傜焼?#   闂傚倷绀侀幖顐﹀磹閻熼偊鐔嗘慨妞诲亾鐠侯垶鏌涢幇闈涙灍闁哄拋鍓氶幈銊モ攽閸℃顔塐M_SPMI_ADC_TM5=y闂傚倷鐒︾€笛呯矙閹存繍鐒藉┑鍌滎煩-tm 缂傚倷鑳堕搹搴ㄥ矗鎼淬劌绀傛繛鎴炃氶弸搴ㄦ煏韫囧鈧牠鍩涢幘缁樼厱妞ゆ劧绲挎俊鍥煕鐎ｎ偅宕岄柟铏墵閸╋繝宕掑鎰濠电姷鏁搁崑鐐差焽濞嗘搩鏁勯柟瀵稿У椤洘绻濋弴鐙€鐓痚rmal zone 闂備浇宕甸崰鎰洪幋锔藉殑闁割偅娲栭弸渚€鏌曢崼婵愭Ч闁?#         QCOM_SPMI_TEMP_ALARM=y闂傚倷鐒︾€笛呯矙閹存繐鑰挎い顏呭絺C die 濠电姷鏁搁崑鐐哄箰閹绢喖鐤炬繛鎴炲焹閸嬫挾鎲撮崟顐熸灆閻庤娲忛崝宥囨崲濠靛妞藉ù锝囶焾闊﹂梻?#         SENSORS_IIO_HWMON=y闂傚倷鐒︾€笛呯矙閹存繐鑰挎繛锝嗙搶 闂傚倸鍊风欢锟犲磻閸涱厾鏆嗛柛娑橈功椤╂煡鏌涢幘妤€瀚惃?hwmon 闂傚倷绀侀幖顐⑽涘▎鎾崇闁告劘顕滈懓鍧楁煕椤愶絾绀冮柡?#         QCOM_LLCC=y闂傚倷鐒︾€笛呯矙閹达附鍋嬪┑鐘插亰閼版寧銇勯弽銊х煂婵☆偒鍨抽幉姝岀疀閺囩噥娼熼梺鎸庢閺侇噣宕戦幘鏂ユ婵炲懓娅曢崹褰掑极椤曗偓瀹曞ジ寮撮悙娈挎Т闂佽崵濮惧▍锝夊磿閵堝鍋熼柕鍫濐槹閻?set -o pipefail
SRC=/mnt/f/thor/work/kernels/linux-6.14
TMP=/dev/shm/linux-6.14
OUT=/mnt/f/thor/work/dts-mainline/out

export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-

echo "=== [1/4] 婵犵數濮伴崹鐓庘枖濞戞氨鐭撻柟缁㈠枛閺勩儲淇婇妶鍛櫣缂佲偓?tmpfs ==="
date
rm -rf "$TMP"
cp -a "$SRC" "$TMP" || exit 1
date

echo "=== [2/4] 闂傚倷娴囬妴鈧柛瀣尵閹叉悂鎮ч崼婵堢懆闁汇埄鍨扮壕顓犳?==="
cd "$TMP" || exit 1
make olddefconfig >/dev/null 2>&1
./scripts/config --enable I2C_QCOM_GENI --enable PHY_QCOM_SNPS_EUSB2 --enable PHY_QCOM_EUSB2_REPEATER --enable PHY_QCOM_I2C_EUSB2_REPEATER --enable PHY_QCOM_USB_SNPS_FEMTO_V2 --enable PHY_QCOM_QMP_USB --enable USB_LIBCOMPOSITE --enable USB_CONFIGFS --enable USB_CONFIGFS_SERIAL --enable USB_CONFIGFS_ACM --enable USB_F_ACM --enable USB_F_SERIAL --enable QCOM_TSENS --enable QCOM_SPMI_ADC_TM5 --enable QCOM_SPMI_TEMP_ALARM --enable SENSORS_IIO_HWMON --enable QCOM_LLCC --enable DRM_MSM --enable DRM_MSM_DSI --enable DRM_MSM_DSI_7NM_PHY --enable DRM_FBDEV_EMULATION --enable DRM_PANEL_XIAOMI_L138 --enable SM_DISPCC_8450 --enable SM_GPUCC_8450 --enable BACKLIGHT_CLASS_DEVICE
make olddefconfig 2>&1 | tail -3
echo "--- 缂傚倸鍊搁崐鐑芥倿閿曞倸绠板┑鐘崇閸?---"
grep -E '^CONFIG_(I2C_QCOM_GENI|PHY_QCOM_SNPS_EUSB2|PHY_QCOM_EUSB2_REPEATER|PHY_QCOM_I2C_EUSB2_REPEATER|USB_CONFIGFS_ACM|QCOM_TSENS|QCOM_SPMI_ADC_TM5|QCOM_SPMI_TEMP_ALARM|SENSORS_IIO_HWMON|QCOM_LLCC)=' .config

echo "=== [3/4] 缂傚倸鍊搁崐鎼佸磹瑜版帗鍋嬮柣鎰劋閸?==="
date
make -j12 Image 2>&1 | tail -25
date

echo "=== [4/4] 婵犵數鍋涢悺銊х尵閸岀偛绀冮柕濠忓濡?==="
if [ -f "$TMP/arch/arm64/boot/Image" ]; then
	cp -f "$TMP/arch/arm64/boot/Image" "$OUT/boot/Image-thor-614dsp4"
	ls -l "$OUT/boot/Image-thor-614dsp4"
	echo BUILD_OK
else
	echo BUILD_FAILED
	exit 1
fi
