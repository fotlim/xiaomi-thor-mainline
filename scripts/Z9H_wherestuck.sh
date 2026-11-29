#!/bin/bash
echo "=== full process table (top 25) ==="
ps -ef | head -25
echo
echo "=== anything matching our build ==="
ps -ef | grep -E 'Z9F|make|cp -a|tar|cc1|aarch64' | grep -v grep
echo
echo "=== kernel threads jam? ==="
cat /proc/loadavg