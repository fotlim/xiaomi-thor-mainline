#!/bin/bash
# ZAF: the decisive A/B test for the "random freeze".
#
# Yesterday base1..3 (two 30 s sleeps) froze 3/3 using thor-mt1.dtb
# (ramoops with mem-type=<1>, i.e. NON-CACHED writes into reserved-memory
# at 0xa7000000).  Today every probe used thor-nomap.dtb and none froze.
#
# Same init, same kernel -- only the DTB differs.
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out

for VARIANT in nomap mt1; do
	echo "=== base with thor-$VARIANT.dtb ==="
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-step" \
		"$S/init_p83.c" 100 "$O/thor-$VARIANT.dtb" "$O/boot/thor-b$VARIANT.img" >/dev/null 2>&1
	ls -l "$O/boot/thor-b$VARIANT.img"
done
echo "built bnomap bmt1"