#!/bin/bash
cd /var/tmp/kbuild || exit 1
for p in /mnt/f/thor/work/dts-mainline/patches/audioreach-tdm-v4/*.patch; do
	echo "=== $p ==="
	patch -p1 --dry-run < "$p" 2>&1 | tail -8
done
