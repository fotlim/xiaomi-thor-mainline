#!/bin/bash
V=/mnt/f/thor/work/dts-mainline/ref/sm8450.dtsi
echo "=== vendor sm8450.dtsi 里 usb/typec/vbus 相关 ==="
grep -n -iE 'usb|vbus|typec|eusb2|repeater' "$V" | head -60