#!/bin/bash
cd /home/builder/thor-mainline/logdump || exit 1

echo "=== 文件 ==="
ls -l dtb1.dtb dtb2.dtb 2>/dev/null

echo "=== dtc 校验 dtb2 ==="
dtc -q -I dtb -O dts dtb2.dtb -o /tmp/dtb2.dts && echo "dtc OK, $(wc -l < /tmp/dtb2.dts) 行" || echo "dtc FAIL"

echo "=== bootargs / initrd / memory / framebuffer ==="
grep -n 'bootargs' /tmp/dtb2.dts
grep -n 'linux,initrd-start\|linux,initrd-end' /tmp/dtb2.dts
grep -n 'memory@' /tmp/dtb2.dts | head
grep -n 'simple-framebuffer' /tmp/dtb2.dts

echo "=== regulators-1 里还剩谁 ==="
awk '/regulators-1 \{/,/^\t\t\};/' /tmp/dtb2.dts | grep -E '^\t+\t+[a-z0-9]+:|compatible' | head -20