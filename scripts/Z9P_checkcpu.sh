#!/bin/bash
echo "cc1 count:"
ps -eo comm | grep -c '^cc1'
echo "make count:"
ps -eo comm | grep -c '^make'
echo "load:"
cat /proc/loadavg
echo "memory:"
free -h | head -2
echo "objects:"
find /dev/shm/linux-6.14 -name '*.o' 2>/dev/null | wc -l
echo "recent objects (last 120s):"
find /dev/shm/linux-6.14 -name '*.o' -newermt '-120 seconds' 2>/dev/null | wc -l