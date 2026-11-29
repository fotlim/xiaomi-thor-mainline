#!/bin/bash
W=/home/builder/thor-mainline/stage0-act4
echo "=== loader_main 尾部（跳转段）==="
aarch64-linux-gnu-objdump -d "$W/stage0.elf" | sed -n '/<loader_main>:/,/^$/p' | tail -22
echo
echo "=== boot_dtb 变量位置 ==="
aarch64-linux-gnu-nm -n "$W/stage0.elf" | grep -E "boot_dtb|__stack_top|__img_start|__dtb_start"