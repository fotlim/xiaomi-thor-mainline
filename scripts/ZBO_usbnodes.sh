#!/bin/bash
A=/mnt/f/thor/work/kernels/linux-6.14/arch/arm64/boot/dts/qcom/sm8450.dtsi
echo "=== usb_1 / dwc3 / hsphy 节点 ==="
grep -n -A6 -E 'usb_1: usb@1c00000|usb_1_dwc3:|usb_1_hsphy:|usb_1_qmpphy:' "$A" | head -60
echo "=== qupv3_id_2 / i2c5 ==="
grep -n -E 'qupv3_id_2:|i2c5:|qmp_ |geniqup' "$A" | head -20
echo "=== 驱动是否在树上 ==="
B=/mnt/f/thor/work/kernels/linux-6.14
grep -rn "nxp,eusb2-repeater" "$B/drivers" --include=*.c | head -3
grep -rn "CONFIG_I2C_QCOM_GENI\|CONFIG_USB_DWC3\|CONFIG_PHY_QCOM_EUSB2\|CONFIG_TYPEC" "$B/.config" | head -12