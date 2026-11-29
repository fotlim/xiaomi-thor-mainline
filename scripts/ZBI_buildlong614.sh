#!/bin/bash
# ZBI: 6.14 长空闲对照 —— 单次睡 200 s（6.13 在 60 s 就挂），WD=233
#   用来确认交付配置（6.14 + 614b.dtb）在"长空闲"下也稳定
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BASE="console=tty0 loglevel=8 ignore_loglevel panic=10 iomem=relaxed"

TMP="$S/_p101_l200.c"
sed "s/#define SLEEP_SEC 30/#define SLEEP_SEC 200/" "$S/init_p101.c" > "$TMP"
BOOTARGS="$BASE" bash "$S/E4_build_logdump.sh" \
	"$O/boot/Image-thor-614" "$TMP" 233 \
	"$O/sm8475-xiaomi-thor-614b.dtb" "$O/boot/thor-l614.img" >/dev/null 2>&1
rm -f "$TMP"
ls -l "$O/boot/thor-l614.img"
echo "built l614 (6.14 + 614b, single sleep 200s => T=208, WD=233)"