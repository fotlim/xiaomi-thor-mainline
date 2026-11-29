#!/bin/bash
L=/home/builder/thor-mainline/linux
echo "=== emergency_restart ==="
grep -n -A12 "^void emergency_restart" $L/kernel/reboot.c
echo "=== sysrq b handler ==="
grep -n -B2 -A8 "sysrq_handle_reboot" $L/drivers/tty/sysrq.c
echo "=== kmsg_dump callers ==="
grep -rn "kmsg_dump(" $L/kernel/reboot.c
echo "=== machine_emergency_restart (arm64) ==="
grep -rn -A10 "machine_emergency_restart" $L/arch/arm64/kernel/process.c | head -30
