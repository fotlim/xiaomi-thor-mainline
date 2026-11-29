#!/bin/bash
# ZBE: 4 格对照的另外两格 —— 把"内核"和"DTB"分开
#   已有数据：
#     6.13(Image-thor-step) + thor-nomap.dtb  -> p83 挂死 3/3（今天 16:39-16:44）+ 4/4（14:49）
#     6.14(Image-thor-614)  + sm8475-...-614b -> p83 正常 3/3（今天 16:23-16:31）
#   还缺：
#     c613b = 6.13 + 614b.dtb
#     c14nm = 6.14 + thor-nomap.dtb
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BASE="console=tty0 loglevel=8 ignore_loglevel panic=10 iomem=relaxed"

BOOTARGS="$BASE" bash "$S/E4_build_logdump.sh" \
	"$O/boot/Image-thor-step" "$S/init_p83.c" 100 \
	"$O/sm8475-xiaomi-thor-614b.dtb" "$O/boot/thor-c613b.img" >/dev/null 2>&1
ls -l "$O/boot/thor-c613b.img"

BOOTARGS="$BASE" bash "$S/E4_build_logdump.sh" \
	"$O/boot/Image-thor-614" "$S/init_p83.c" 100 \
	"$O/thor-nomap.dtb" "$O/boot/thor-c14nm.img" >/dev/null 2>&1
ls -l "$O/boot/thor-c14nm.img"
echo "built c613b c14nm"