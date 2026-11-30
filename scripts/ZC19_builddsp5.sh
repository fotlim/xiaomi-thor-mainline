#!/bin/bash
# ZC19: 缂傚倸鍊搁崐鐑芥倿閿曞倶鈧啳绠涘☉妯碱槯濠电偞鍨跺銊х不閺傛５褰掓晲閸偅缍堟繝娈垮枟缁秹濡甸崟顖氱睄闁稿本鑹炬禒姗€姊烘潪鎵槮闁绘牕銈稿濠氬灳閹颁礁鎮戦梺鍛婁緱閸犳牠寮抽崼銉︹拺閻犲洦褰冮惁銊╂煕閵娿倕宓嗘い銏¤壘閳诲酣骞橀弶鎴滅病闂佽閰ｅ褔骞楀鍩跺洭鍩￠崨顔规嫼?ZC11 闂傚倸鍊烽懗鍓佹兜閸洖鐤鹃柣鎰ゴ閺嬪秹鏌ㄥ┑鍡╂Ф闁逞屽厸缁舵艾鐣烽妸鈺婃晩闂佹鍨遍悘鍐ㄢ攽閻樺灚鏆╁┑顔碱嚟閹广垽骞掗弮鍌滅劶?#   闂傚倸鍊风粈渚€骞栭锕€纾归柣鐔煎亰閻斿棙鎱ㄥ璇蹭壕閻犱警鍨堕弻娑㈠箛闂堟稒鐏嶉梺鍝勬媼閸撴岸骞堥妸銉㈡斀闁糕剝顭囬濉怣_SPMI_ADC_TM5=y闂傚倸鍊烽悞锔锯偓绗涘懐鐭欓柟瀛樼箥閻掕棄鈹戦崒婊庣叐-tm 缂傚倸鍊烽懗鍫曟惞鎼淬劌鐭楅幖娣妼缁€鍌涚箾閹寸們姘跺几鎼淬劍鐓忛煫鍥ь儏閳ь剚鐗犻崺娑㈠箻缂佹鍘卞銈嗗姧缁叉寧淇婇崶顒佺厱閻庯綆鍋呭畷宀勬煙閾忣偆澧甸柛鈺嬬節瀹曟帒顭ㄩ幇顔绢槰婵犵數濮烽弫鎼佸磻閻愬樊鐒芥繛鍡樻惄閺佸嫰鏌熺€电校妞ゎ偅娲樼换婵嬪即閻欌偓閻撶棜rmal zone 闂傚倷娴囧畷鐢稿窗閹邦優娲箣閿旇棄娈戦梺鍓插亝濞叉牠寮告笟鈧弻鏇㈠醇濠垫劖效闂?#         QCOM_SPMI_TEMP_ALARM=y闂傚倸鍊烽悞锔锯偓绗涘懐鐭欓柟瀛樼箰閼版寧銇勯鍛岛C die 婵犵數濮烽弫鎼佸磻閻愬搫绠伴柟缁㈠枛閻ょ偓绻涢幋鐐茬劰闁稿鎸鹃幉鎾礋椤愮喐鐏嗛柣搴ゎ潐濞插繘宕濆鍥ㄥ床婵犻潧顑呭钘壝归敐鍥剁劸闂婏箓姊?#         SENSORS_IIO_HWMON=y闂傚倸鍊烽悞锔锯偓绗涘懐鐭欓柟瀛樼箰閼版寧绻涢敐鍡欐惗 闂傚倸鍊搁崐椋庢閿熺姴纾婚柛娑卞幘閺嗗棝鏌涘☉姗堝姛妞も晜鐓￠弻娑㈠箻濡も偓鐎氼剟鎯?hwmon 闂傚倸鍊风粈渚€骞栭鈶芥稑鈻庨幘宕囶唶闂佸憡鍔橀婊堟嚀閸ф鐓曟い鎰剁稻缁€鍐煛?#         QCOM_LLCC=y闂傚倸鍊烽悞锔锯偓绗涘懐鐭欓柟杈鹃檮閸嬪鈹戦悩鎻掍喊闁肩増瀵ч妵鍕冀閵娧呯厒濠碘槅鍋掗崹鎶藉箟濮濆瞼鐤€闁哄洨鍣ュ鐔兼⒑閹稿孩顥堥柡渚囧櫍瀹曟垿骞橀弬銉︻潔濠电偛鎳撳▍鏇㈠垂瑜版帒鏋佹い鏇楀亾鐎规洖銈稿鎾倷濞堟寧孝闂備浇宕垫慨鎯р枍閿濆纾块柕鍫濐槹閸嬬喖鏌曢崼婵愭Ч闁?set -o pipefail
SRC=/mnt/f/thor/work/kernels/linux-6.14
TMP=/dev/shm/linux-6.14
OUT=/mnt/f/thor/work/dts-mainline/out

export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-

echo "=== [1/4] 濠电姷鏁告慨浼村垂閻撳簶鏋栨繛鎴炴皑閻捇鏌熺紒銏犳灈闁哄嫨鍎叉穱濠囧Χ閸涱喖娅ｇ紓浣插亾?tmpfs ==="
date
rm -rf "$TMP"
cp -a "$SRC" "$TMP" || exit 1
date

echo "=== [2/4] 闂傚倸鍊峰ù鍥Υ閳ь剟鏌涚€ｎ偅灏甸柟鍙夋倐閹囧醇濠靛牏鎳嗛梺姹囧焺閸ㄦ壆澹曢鐘愁潟?==="
cd "$TMP" || exit 1
make olddefconfig >/dev/null 2>&1
./scripts/config --enable I2C_QCOM_GENI --enable PHY_QCOM_SNPS_EUSB2 --enable PHY_QCOM_EUSB2_REPEATER --enable PHY_QCOM_I2C_EUSB2_REPEATER --enable PHY_QCOM_USB_SNPS_FEMTO_V2 --enable PHY_QCOM_QMP_USB --enable USB_LIBCOMPOSITE --enable USB_CONFIGFS --enable USB_CONFIGFS_SERIAL --enable USB_CONFIGFS_ACM --enable USB_F_ACM --enable USB_F_SERIAL --enable QCOM_TSENS --enable QCOM_SPMI_ADC_TM5 --enable QCOM_SPMI_TEMP_ALARM --enable SENSORS_IIO_HWMON --enable QCOM_LLCC --enable DRM_MSM --enable DRM_MSM_DSI --enable DRM_MSM_DSI_7NM_PHY --enable DRM_FBDEV_EMULATION --enable DRM_PANEL_XIAOMI_L138 --enable SM_DISPCC_8450 --enable SM_GPUCC_8450 --enable BACKLIGHT_CLASS_DEVICE
make olddefconfig 2>&1 | tail -3
echo "--- 缂傚倸鍊搁崐鎼佸磹閻戣姤鍊块柨鏇炲€哥粻鏉库攽閻樺磭顣查柛?---"
grep -E '^CONFIG_(I2C_QCOM_GENI|PHY_QCOM_SNPS_EUSB2|PHY_QCOM_EUSB2_REPEATER|PHY_QCOM_I2C_EUSB2_REPEATER|USB_CONFIGFS_ACM|QCOM_TSENS|QCOM_SPMI_ADC_TM5|QCOM_SPMI_TEMP_ALARM|SENSORS_IIO_HWMON|QCOM_LLCC)=' .config

echo "=== [3/4] 缂傚倸鍊搁崐鎼佸磹閹间礁纾圭憸鐗堝笚閸嬪鏌ｉ幇顔煎妺闁?==="
date
make -j12 Image 2>&1 | tail -25
date

echo "=== [4/4] 濠电姷鏁搁崑娑㈡偤閵娧呭暗闁稿瞼鍋涚粈鍐煏婵犲繐顩俊?==="
if [ -f "$TMP/arch/arm64/boot/Image" ]; then
	cp -f "$TMP/arch/arm64/boot/Image" "$OUT/boot/Image-thor-614dsp5"
	ls -l "$OUT/boot/Image-thor-614dsp5"
	echo BUILD_OK
else
	echo BUILD_FAILED
	exit 1
fi
