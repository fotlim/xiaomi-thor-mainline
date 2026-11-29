#!/bin/bash
echo "nproc: $(nproc)"
echo "cpuinfo count: $(grep -c ^processor /proc/cpuinfo)"
echo "wsl config:"
cat /etc/wsl.conf 2>/dev/null || echo "(none)"
echo
echo "cgroup cpu limit:"
cat /sys/fs/cgroup/cpu.max 2>/dev/null || cat /sys/fs/cgroup/cpu/cpu.cfs_quota_us 2>/dev/null || echo "(none)"
echo
echo "top cpu consumers:"
ps -eo pcpu,comm --sort=-pcpu | head -8