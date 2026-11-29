#!/bin/bash
B=/mnt/f/thor/work/kernels/linux-6.14
echo "=== 树里有没有 eusb2 repeater 驱动 ==="
grep -rln "eusb2" "$B/drivers" "$B/Documentation/devicetree/bindings" 2>/dev/null | head -10
echo "=== 配置里相关符号 ==="
grep -nE "EUSB2|REPEATER|PHY_QCOM|TYPEC_UCSI|USB_GADGET|USB_CONFIGFS|USB_LIBCOMPOSITE" "$B/.config" | head -25
echo "=== i2c geni 是模块，模块文件在不在 ==="
find "$B" -name 'i2c-qcom-geni*.ko' 2>/dev/null | head -3
ls -d "$B/drivers/i2c/busses" >/dev/null && echo "(busses dir ok)"