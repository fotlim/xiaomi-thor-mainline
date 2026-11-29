#!/bin/bash
K=/mnt/f/thor/work/kernels/linux-6.14
echo "=== phy-qcom-snps-eusb2.c 里 vbus / 通知 ==="
grep -n 'vbus\|VBUS\|extcon\|notify\|role' "$K/drivers/phy/qualcomm/phy-qcom-snps-eusb2.c" | head -30
echo
echo "=== 该驱动 probe 需要哪些 supply/property ==="
grep -n 'devm_regulator_get\|device_property\|of_property\|devm_gpiod_get' "$K/drivers/phy/qualcomm/phy-qcom-snps-eusb2.c" | head -20
echo
echo "=== dwc3 里 vbus 相关（是否有 extcon/role 通知） ==="
grep -rn 'usb_role_switch\|extcon\|vbus_draw\|set_vbus' "$K/drivers/usb/dwc3/core.c" "$K/drivers/usb/dwc3/gadget.c" | head -20
echo
echo "=== 本机 vendor DT 里 adc / thermal 关键字 ==="
grep -n 'adc\|thermal\|tsens' /mnt/f/thor/work/dts-mainline/ref/sm8450.dtsi | head -40