#!/bin/bash
# ZEI: peek/poke 版 console（p172）+ Image-thor-614dsp6 + panel4 DTB
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614dsp6" "$S/init_p172.c" 1800 \
	"$O/thor-panel4.dtb" "$O/boot/thor-panel10.img" >/dev/null 2>&1
ls -l "$O/boot/thor-panel10.img"
echo built