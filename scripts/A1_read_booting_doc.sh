#!/bin/bash
K=/home/builder/thor-mainline/linux
D="$K/Documentation/arch/arm64/booting.rst"
echo "=== text_offset / image_size / flags ==="
grep -n -A4 "text_offset\|image_size\|flags" "$D" | sed -n '1,80p'
echo
echo "=== 异常级 / 缓存 / 寄存器约定 ==="
grep -n -B2 -A6 "EL1\|EL2\|D-cache\|x0" "$D" | sed -n '1,120p'