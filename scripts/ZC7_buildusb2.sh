#!/bin/bash
# ZC7: 造 thor-usb2.dtb —— 专门为"绕过 tlmm 不可用"设计的 USB 变体
#
# 日志已经指出链条（nodrm614.dtb + 无 console 的完整日志）：
#   platform a600000.usb: deferred probe pending: supplier 88e3000.phy not ready
#   platform 88e3000.phy: deferred probe pending: wait for supplier .../i2c@994000/repeater@4f
#   platform 994000.i2c:  deferred probe pending: (reason unknown)      <-- 根在这里
# 而 sm8450.dtsi 里 i2c5 节点自带：
#   pinctrl-names = "default";  pinctrl-0 = <&qup_i2c5_data_clk>;
# qup_i2c5_data_clk 是 tlmm 的 pin 状态，tlmm 一 enable 就 SError（Gunyah stage-2），
# 所以 devm_pinctrl_get() 永远 -EPROBE_DEFER —— 所有 QUP 设备（i2c/spi/uart）全卡死。
#
# 本变体（三件事）：
#   1) 删掉 i2c5 / usb_1 / usb_1_hsphy / usb_1_dwc3 的 pinctrl 属性
#      （引脚是 ABL 留在硬件上的状态，内核不去改就还能用）
#   2) usb_1_hsphy 不再等 NXP repeater（主线没有这个驱动）
#   3) pm8350c gpio7 挂 gpio-hog，把 repeater 从复位里放出来
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
K=/mnt/f/thor/work/kernels/linux-6.14
Q=$K/arch/arm64/boot/dts/qcom

LEVEL="${1:-low}"
OUTDTS=/tmp/thor-usb2.dts

python3 - "$O/sm8475-xiaomi-thor.dts" "$OUTDTS" "$LEVEL" <<'PY'
import sys
src, dst, level = sys.argv[1], sys.argv[2], sys.argv[3]
s = open(src, encoding='utf-8').read()

def once(old, new, tag):
    global s
    if old not in s:
        sys.exit('找不到：' + tag)
    s = s.replace(old, new, 1)

# 1) hsphy 不等 repeater
once('\tphys = <&nxp_eusb2_repeater>;\n',
     '\t/* 实验变体：主线没有 nxp,eusb2-repeater 驱动 */\n\t/delete-property/ phys;\n',
     'hsphy phys')

# 2) i2c5 去掉 pinctrl（tlmm 不可用）
once('&i2c5 {\n\tclock-frequency = <100000>;\n',
     '&i2c5 {\n\tclock-frequency = <100000>;\n'
     '\t/* 实验变体：tlmm 不可用，别向 pinctrl 要 pin 状态 */\n'
     '\t/delete-property/ pinctrl-0;\n'
     '\t/delete-property/ pinctrl-names;\n',
     'i2c5 pinctrl')

# 3) usb 三个节点也去掉 pinctrl（有就删，没有也无害）
once('&usb_1 {\n\tqcom,select-utmi-as-pipe-clk;\n',
     '&usb_1 {\n\tqcom,select-utmi-as-pipe-clk;\n'
     '\t/delete-property/ pinctrl-0;\n'
     '\t/delete-property/ pinctrl-names;\n',
     'usb_1 pinctrl')

once('&usb_1_dwc3 {\n',
     '&usb_1_dwc3 {\n'
     '\t/delete-property/ pinctrl-0;\n'
     '\t/delete-property/ pinctrl-names;\n',
     'usb_1_dwc3 pinctrl')

once('&usb_1_hsphy {\n',
     '&usb_1_hsphy {\n'
     '\t/delete-property/ pinctrl-0;\n'
     '\t/delete-property/ pinctrl-names;\n',
     'usb_1_hsphy pinctrl')

# 4) pm8350c gpio7 hog 释放 repeater 复位
anchor = '&pm8350c_gpios {\n'
once(anchor,
     anchor + ('\t/* 实验变体：不靠任何驱动，开机就把 eUSB2 repeater 的复位放开 */\n'
               '\teusb2_reset_hog: eusb2-reset-hog {\n'
               '\t\tgpio-hog;\n'
               '\t\tgpios = <7 GPIO_ACTIVE_HIGH>;\n'
               '\t\toutput-%s;\n'
               '\t\tline-name = "eusb2_nrst";\n'
               '\t};\n\n') % level,
     'gpio-hog')

open(dst, 'w', encoding='utf-8').write(s)
print('wrote', dst)
PY

cpp -nostdinc -I "$K/include" -I "$Q" -I "$K/arch/arm64/boot/dts" \
	-undef -D__DTS__ -x assembler-with-cpp -o /tmp/thor-usb2.cpp.dts "$OUTDTS" 2>&1 | head -20
dtc -q -I dts -O dtb -o "$O/thor-usb2.dtb" /tmp/thor-usb2.cpp.dts 2>&1 | head -20
ls -l "$O/thor-usb2.dtb"
echo "--- i2c5 现在还有没有 pinctrl ---"
dtc -I dtb -O dts "$O/thor-usb2.dtb" 2>/dev/null | sed -n '/i2c@994000/,/};/p' | grep -E 'pinctrl|clock-frequency|status' | head