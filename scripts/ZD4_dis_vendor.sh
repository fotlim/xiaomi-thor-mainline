#!/bin/bash
# ZD4: 反汇编 vendor 的 repeater 驱动模块，找它的初始化寄存器序列
M=/mnt/f/thor/work/dts-mainline/ref/vendor_mods
O=/mnt/f/thor/work/dts-mainline/out
cd "$M" || exit 1

for f in repeater-i2c-eusb2.ko phy-msm-snps-eusb2.ko; do
	echo "===================== $f ====================="
	aarch64-linux-gnu-objdump -d "$f" > "$O/${f%.ko}.dis" 2>/dev/null
	aarch64-linux-gnu-objdump -s -j .rodata "$f" > "$O/${f%.ko}.rodata" 2>/dev/null
	echo "--- 关键字符串（含地址） ---"
	aarch64-linux-gnu-objdump -s -j .rodata "$f" 2>/dev/null | grep -iE 'repeater|vbus|init device|version' | head -10
	echo "--- 符号 ---"
	aarch64-linux-gnu-nm "$f" 2>/dev/null | grep -iE ' [tT] ' | head -25
	echo
done

echo "===================== repeater 里的常量写操作 ====================="
grep -nE 'mov[ \t]+w2, #|bl.*regmap|bl.*i2c|strb' "$O/repeater-i2c-eusb2.dis" | head -60