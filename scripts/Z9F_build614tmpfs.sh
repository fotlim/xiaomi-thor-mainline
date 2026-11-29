#!/bin/bash
# Z9F: build linux-6.14 on tmpfs.
#
# The source tree lives on F: (drvfs).  Compiling there is brutally slow because
# every .o write goes through the Windows filesystem layer -- measured ~20
# objects/minute, i.e. over three hours.  Copy the tree into /dev/shm (13 GiB
# tmpfs, backed by RAM only -- no C: disk growth) and build there instead.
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

echo "=== build on tmpfs ==="
cd "$TMP" || exit 1
make -j12 Image 2>&1 | tail -25
date

if [ -f "$TMP/arch/arm64/boot/Image" ]; then
	cp -f "$TMP/arch/arm64/boot/Image" "$OUT/boot/Image-thor-614"
	ls -l "$OUT/boot/Image-thor-614"
	echo BUILD_OK
else
	echo BUILD_FAILED
	exit 1
fi