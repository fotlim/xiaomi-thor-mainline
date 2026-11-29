#!/bin/bash
W=/home/builder/thor-mainline/stage0-act6
echo "=== 符号 ==="
aarch64-linux-gnu-nm -n "$W/stage0.elf" | grep -E "loader_main|wd_entry|psci_conduit|boot_dtb|_start|loader_entry"
echo
echo "=== wd_entry（看门狗核） ==="
aarch64-linux-gnu-objdump -d "$W/stage0.elf" | sed -n '/<wd_entry>:/,/^$/p'
echo
echo "=== loader_main 中 psci_call 的 hvc/smc 分支 ==="
aarch64-linux-gnu-objdump -d "$W/stage0.elf" | grep -n -E "hvc|smc" | head -20