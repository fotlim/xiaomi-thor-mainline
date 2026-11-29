#!/bin/bash
W=/home/builder/thor-mainline/initrdexp
echo "=== wd_seconds / psci_conduit 的位置与初值 ==="
aarch64-linux-gnu-nm -n "$W/stage0.elf" | grep -E "wd_seconds|psci_conduit|__initrd_start|__initrd_end|__dtb_start|__img_start"
echo
echo "=== .data 段内容（前 32 字节）==="
aarch64-linux-gnu-readelf -x .data "$W/stage0.elf" | head -6
echo
echo "=== wd_entry 里读 wd_seconds 的指令 ==="
aarch64-linux-gnu-objdump -d "$W/stage0.elf" | sed -n '/<wd_entry>:/,/^$/p' | head -14