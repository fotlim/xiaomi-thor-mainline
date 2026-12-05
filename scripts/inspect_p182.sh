#!/bin/bash
F=/mnt/f/thor/work/dts-mainline/scripts/init_p182.c
echo "=== wf / slp_ms 定义 ==="
grep -n 'static s64 wf\|static void slp_ms\|static s64 mkdirat' "$F"
echo "=== wf 函数体 ==="
awk '/static s64 wf\(/,/^}/' "$F"
echo "=== slp_ms 函数体 ==="
awk '/static void slp_ms\(/,/^}/' "$F"
echo "=== 命令分发锚点 ==="
grep -n 'seq(line, "cat")\|seq(line, "ls")\|seq(line, "fbmap")\|seq(line, "h")' "$F"
echo "=== gadget UDC/soft_connect 后 ttyGS0 段行号 ==="
grep -n 'SYS_openat.*ttyGS0\|THOR mainline console\|gfd = -1' "$F"