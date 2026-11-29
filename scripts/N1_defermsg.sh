#!/bin/bash
K=/home/builder/thor-mainline/linux
echo "=== 内核里 deferred probe pending 的打印位置与格式 ==="
grep -rn "deferred probe pending" "$K/drivers/base/" | head
echo
sed -n '/deferred probe pending/,+12p' "$K/drivers/base/dd.c" | head -30
echo
echo "=== 谁打印 'failed to initialize core' ==="
grep -rn "initialize core" "$K/drivers/" | head -10