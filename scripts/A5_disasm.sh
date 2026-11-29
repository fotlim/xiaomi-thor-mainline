#!/bin/bash
W=/home/builder/thor-mainline/stage0
echo "=== 符号地址（链接地址=文件偏移）==="
aarch64-linux-gnu-nm -n "$W/stage0.elf" | grep -E "__img_start|__img_end|__dtb_start|__dtb_end|__stack|__blob_size|loader_main|loader_entry"
echo
echo "=== loader_main 反汇编 ==="
aarch64-linux-gnu-objdump -d "$W/stage0.elf" | sed -n '/<loader_main>:/,/^$/p'