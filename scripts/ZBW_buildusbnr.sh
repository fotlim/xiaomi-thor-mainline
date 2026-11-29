#!/bin/bash
# ZBW: 造一个"不等 NXP eUSB2 repeater 驱动"的 DTB
#
# 事实：mainline 6.14 的 drivers/phy/qualcomm/phy-qcom-eusb2-repeater.c 只认
#   qcom,pm8550b-eusb2-repeater / qcom,smb2360-eusb2-repeater
# 本机这颗是 nxp,eusb2-repeater（i2c5 0x4f），主线没有任何驱动认它
# ⇒ usb_1_hsphy 的 phys = <&nxp_eusb2_repeater> 永远解析不了 ⇒ dwc3 永不 probe。
#
# 本变体：
#   1) 把 usb_1_hsphy 里的 phys 属性删掉（不再等它）
#   2) 给 pm8350c gpio7 挂一个 gpio-hog，开机就把 repeater 的复位放开
#      （先试 output-low = 认为复位是低有效；不行再试 output-high）
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
K=/mnt/f/thor/work/kernels/linux-6.14
Q=$K/arch/arm64/boot/dts/qcom

LEVEL="${1:-low}"		# low / high

python3 - "$O/sm8475-xiaomi-thor.dts" "/tmp/thor-usbnr.dts" "$LEVEL" <<'PY'
import sys
src, dst, level = sys.argv[1], sys.argv[2], sys.argv[3]
s = open(src, encoding='utf-8').read()

# 1) 删掉 hsphy 对 repeater 的 phy 依赖
old = '\tphys = <&nxp_eusb2_repeater>;\n'
if old not in s:
    sys.exit('找不到 phys = <&nxp_eusb2_repeater>;')
s = s.replace(old, '\t/* 实验变体：不等 NXP repeater 驱动（主线没有） */\n\t/delete-property/ phys;\n')

# 2) pm8350c gpio7 挂 gpio-hog，开机释放 repeater 复位
anchor = '&pm8350c_gpios {\n'
if anchor not in s:
    sys.exit('找不到 &pm8350c_gpios {')
hog = anchor + ('\t/* 实验变体：不需要任何驱动，开机就把 eUSB2 repeater 的复位放开 */\n'
                '\teusb2_reset_hog: eusb2-reset-hog {\n'
                '\t\tgpio-hog;\n'
                '\t\tgpios = <7 GPIO_ACTIVE_HIGH>;\n'
                '\t\toutput-%s;\n'
                '\t\tline-name = "eusb2_nrst";\n'
                '\t};\n\n') % level
s = s.replace(anchor, hog, 1)

open(dst, 'w', encoding='utf-8').write(s)
print('wrote', dst, 'hog output-%s' % level)
PY

cpp -nostdinc -I "$K/include" -I "$Q" -I "$K/arch/arm64/boot/dts" \
	-undef -D__DTS__ -x assembler-with-cpp \
	-o /tmp/thor-usbnr.cpp.dts /tmp/thor-usbnr.dts 2>&1 | head -20

dtc -q -I dts -O dtb -o "$O/thor-usbnr.dtb" /tmp/thor-usbnr.cpp.dts 2>&1 | head -20
ls -l "$O/thor-usbnr.dtb"
dtc -I dtb -O dts "$O/thor-usbnr.dtb" 2>/dev/null | grep -A6 'eusb2-reset-hog' | head -10