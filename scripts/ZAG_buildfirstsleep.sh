#!/bin/bash
# ZAG: with a fixed 30 s second sleep, bisect the FIRST sleep length.
#
# Facts:
#   1 + 30   -> survived        (t1x30)
#   30 + 1   -> survived        (t30x1)
#   20 + 20  -> survived        (t2x20)
#   30 + 30  -> froze 3/3+2/2   (base, bnomap/bmt1)
#   one sleep up to 120 s -> survived
#
# So it looks like BOTH sleeps must be long.  Fix the second at 30 s and vary
# the first: 5 / 15 / 25 / 30.
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out

build_one() {
	local s1=$1 s2=30
	local name="t${s1}x${s2}"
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

build_one 5
build_one 15
build_one 25
build_one 30
echo "built t5x30 t15x30 t25x30 t30x30"