#!/bin/bash
# ZAE: single-sleep ladder at longer durations (60 / 90 / 120 s).
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out

build_one() {
	local name=$1 sec=$2
	local T=$((8 + sec))
	local WD=$((T + 25))
	local tmp="$S/_p101_${name}.c"

	sed "s/#define SLEEP_SEC 30/#define SLEEP_SEC $sec/" "$S/init_p101.c" > "$tmp"
	BOOTARGS="console=tty0 loglevel=8 ignore_loglevel panic=10 iomem=relaxed" \
		bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-step" \
		"$tmp" $WD "$O/thor-nomap.dtb" "$O/boot/thor-$name.img" >/dev/null 2>&1
	rm -f "$tmp"
	ls -l "$O/boot/thor-$name.img"
}

build_one s60  60
build_one s90  90
build_one s120 120
echo "built s60 s90 s120"