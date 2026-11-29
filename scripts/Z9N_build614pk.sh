#!/bin/bash
# Z9N: rebuild linux-6.14 on tmpfs with the printk finalize hack applied.
set -o pipefail
SRC=/mnt/f/thor/work/kernels/linux-6.14
TMP=/dev/shm/linux-6.14
OUT=/mnt/f/thor/work/dts-mainline/out

export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-

echo "=== copy tree to tmpfs ==="
date
rm -rf "$TMP"
cp -a "$SRC" "$TMP" || exit 1
date
du -sh "$TMP" 2>/dev/null | tail -1
df -h /dev/shm | tail -1

echo "=== build ==="
cd "$TMP" || exit 1
make -j12 Image 2>&1 | tail -20
date

if [ -f "$TMP/arch/arm64/boot/Image" ]; then
	cp -f "$TMP/arch/arm64/boot/Image" "$OUT/boot/Image-thor-614pk"
	ls -l "$OUT/boot/Image-thor-614pk"
	echo BUILD_OK
else
	echo BUILD_FAILED
	exit 1
fi