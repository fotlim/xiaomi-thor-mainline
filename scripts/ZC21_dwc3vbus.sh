#!/bin/bash
K=/mnt/f/thor/work/kernels/linux-6.14/drivers/usb/dwc3
echo "=== vbus_active 出现处 ==="
grep -rn 'vbus_active' "$K" | head -20
echo
echo "=== set_simple_data / role_switch / extcon ==="
grep -n -A20 'dwc3_set_simple_data' "$K/core.c" | head -40
echo
echo "=== dwc3_probe 里 gadget/host 分支 ==="
grep -n -B3 -A12 'dwc3_gadget_init(dwc)' "$K/core.c" | head -40