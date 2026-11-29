#!/bin/bash
V=/mnt/f/thor/work/dts-mainline/dt/device/thor-fdt.dts
echo "=== vendor pinctrl@f000000 ==="
sed -n '1356,1390p' "$V"
echo
echo "=== vendor: other f1xxxxx nodes ==="
grep -n 'pinctrl@f1\|0xf10\|0x0f10' "$V" | head -10