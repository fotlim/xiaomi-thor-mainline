#!/bin/bash
K=/mnt/f/thor/work/kernels/linux-6.14
echo "=== dwc3 里谁调 usb_udc_vbus_handler ==="
grep -rn 'usb_udc_vbus_handler' "$K/drivers/usb/dwc3" "$K/drivers/usb/gadget/udc/core.c" | head
echo
echo "=== dwc3 role switch / vbus ==="
grep -rn 'vbus\|role_switch' "$K/drivers/usb/dwc3/core.c" | head -20
echo
echo "=== soft_connect 实现 ==="
grep -n -A25 'soft_connect_store' "$K/drivers/usb/gadget/udc/core.c" | head -50
echo
echo "=== DEBUG_FS 有没有开 ==="
grep -nE '^CONFIG_DEBUG_FS|^CONFIG_USB_DWC3_DEBUG|^CONFIG_USB_GADGET_DEBUG_FS' /mnt/f/thor/work/kernels/linux-6.14/.config