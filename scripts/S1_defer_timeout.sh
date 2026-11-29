#!/bin/bash
K=/home/builder/thor-mainline/linux
echo "=== deferred_probe_timeout 的语义 ==="
grep -n "deferred_probe_timeout" "$K/drivers/base/dd.c" | head -20
echo
sed -n '/static int __init deferred_probe_timeout_setup/,/^}/p' "$K/drivers/base/dd.c"
echo
echo "=== 何时触发 timeout work ==="
sed -n '/void deferred_probe_extend_timeout/,/^}/p' "$K/drivers/base/dd.c" | head -25
echo
echo "=== driver_deferred_probe_trigger / enable ==="
sed -n '/static void deferred_probe_timeout_work_func/,/^}/p' "$K/drivers/base/dd.c"