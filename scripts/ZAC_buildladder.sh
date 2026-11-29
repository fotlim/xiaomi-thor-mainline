#!/bin/bash
# ZAC: build the sleep-length ladder (10 / 20 / 30 / 40 s single sleep).
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
W=/home/builder/thor-mainline/logdump
CC=aarch64-linux-gnu-gcc

for S2 in 10 20 30 40; do
	T=$((8 + S2))
	WD=$((T + 25))
	echo "=== SLEEP_SEC=$S2  (T=$T, WD=$WD) ==="
	rm -rf "$W"; mkdir -p "$W/root"/{proc,sys,dev,tmp}
	$CC -nostdlib -static -O2 -fno-stack-protector -fno-builtin \
		-o "$W/root/init" "$S/init_p101.c" -DSLEEP_SEC=$S2 || exit 1
	chmod +x "$W/root/init"
	python3 "$S/mkcpio.py" "$W/root" "$W/ir.cpio" || exit 1
	gzip -9 -f "$W/ir.cpio"
	BOOTARGS="console=tty0 loglevel=8 ignore_loglevel panic=10 iomem=relaxed" \
		bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-step" \
		"$S/init_p101.c" $WD "$O/thor-nomap.dtb" "$O/boot/thor-s$S2.img" >/dev/null 2>&1
	# E4 recompiles init itself, so pass SLEEP_SEC through CFLAGS-free trick:
	echo "  (E4 built it without the define -> rebuilding the image manually)"
	# Rebuild with the define by temporarily injecting it into the source copy
	cp -f "$S/init_p101.c" "$S/init_p101_tmp.c"
	sed -i "s/#define SLEEP_SEC 30/#define SLEEP_SEC $S2/" "$S/init_p101_tmp.c"
	BOOTARGS="console=tty0 loglevel=8 ignore_loglevel panic=10 iomem=relaxed" \
		bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-step" \
		"$S/init_p101_tmp.c" $WD "$O/thor-nomap.dtb" "$O/boot/thor-s$S2.img" >/dev/null 2>&1
	ls -l "$O/boot/thor-s$S2.img"
done
rm -f "$S/init_p101_tmp.c"
echo "built s10 s20 s30 s40"