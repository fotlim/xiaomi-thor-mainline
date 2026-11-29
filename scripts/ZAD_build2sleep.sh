#!/bin/bash
# ZAD: build the two-sleep ladder with correct #define injection.
#
# 2x10 : does a second short sleep already break?
# 2x20 : is 20+20 enough?
# 1x1 + 30 : short first sleep, long second -- is the first duration what matters?
# 30 + 1  : long first, short second -- does a short second one still hang?
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out

build_one() {
	local name=$1 s1=$2 s2=$3
	local T=$((8 + s1 + s2))
	local WD=$((T + 25))
	local tmp="$S/_p102_${name}.c"

	sed -e "s/#define S1 30/#define S1 $s1/" -e "s/#define S2 30/#define S2 $s2/" \
		"$S/init_p102.c" > "$tmp"
	BOOTARGS="console=tty0 loglevel=8 ignore_loglevel panic=10 iomem=relaxed" \
		bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-step" \
		"$tmp" $WD "$O/thor-nomap.dtb" "$O/boot/thor-$name.img" >/dev/null 2>&1
	rm -f "$tmp"
	ls -l "$O/boot/thor-$name.img"
}

build_one t2x10  10 10
build_one t2x20  20 20
build_one t1x30  1  30
build_one t30x1  30 1
echo "built t2x10 t2x20 t1x30 t30x1"