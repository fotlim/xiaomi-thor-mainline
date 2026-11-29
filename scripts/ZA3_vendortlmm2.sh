#!/bin/bash
V=/mnt/f/thor/work/dts-mainline/dt/device/thor-fdt.dts
echo "=== vendor: any tlmm-ish node ==="
grep -n 'tlmm\|pinctrl@' "$V" | head -20
echo
echo "=== vendor: node at f100000 ==="
grep -n 'f100000' "$V" | head -10