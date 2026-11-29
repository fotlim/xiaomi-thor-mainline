#!/bin/bash
echo "=== make processes ==="
ps -ef | grep -E 'make|aarch64-linux-gnu-gcc' | grep -v grep | head -8
echo
echo "=== what is the deepest process doing ==="
ps -ef | tail -5
echo
echo "=== newest object age ==="
find /dev/shm/linux-6.14 -name '*.o' -printf '%T@ %p\n' 2>/dev/null | sort -n | tail -3 | while read t p; do
	echo "$(date -d @${t%.*} '+%H:%M:%S') $p"
done