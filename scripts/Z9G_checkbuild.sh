#!/bin/bash
echo "=== compiler/linker processes ==="
ps -ef | grep -E 'cc1|gcc |ld |as ' | grep -v grep | head -10
echo
echo "=== object count ==="
find /dev/shm/linux-6.14 -name '*.o' 2>/dev/null | wc -l
echo
echo "=== artifacts ==="
ls -l /dev/shm/linux-6.14/vmlinux 2>/dev/null || echo "no vmlinux"
ls -l /dev/shm/linux-6.14/arch/arm64/boot/Image 2>/dev/null || echo "no Image"
echo
echo "=== newest object (is it still being written?) ==="
find /dev/shm/linux-6.14 -name '*.o' -newermt '-60 seconds' 2>/dev/null | wc -l
echo
echo "=== tmpfs ==="
df -h /dev/shm | tail -1
echo
echo "=== loadavg ==="
cat /proc/loadavg