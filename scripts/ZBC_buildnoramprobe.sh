#!/bin/bash
# ZBC: 决定性对照 —— 同一个 p83（就是"随机冻死"的基线），
#      但 DTB 里删掉 ramoops 节点（内核里就没有 pstore kmsg_dumper）。
#
# 若 pstore 的 kmsg_dump 就是 b 路径死锁的原因：
#   有 ramoops 的那套（bnomap 等）会挂死，而这一套应该 4/4 正常。
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BASE="console=tty0 loglevel=8 ignore_loglevel panic=10 iomem=relaxed"

echo "--- 变体 A: 6.13 内核 + thor-noram.dtb（无 ramoops）---"
BOOTARGS="$BASE" bash "$S/E4_build_logdump.sh" \
	"$O/boot/Image-thor-step" "$S/init_p83.c" 100 \
	"$O/thor-noram.dtb" "$O/boot/thor-bnoram.img" >/dev/null 2>&1
ls -l "$O/boot/thor-bnoram.img"

echo "--- 变体 B: 6.14 内核 + 交付 DTB 去掉 ramoops ---"
python3 "$S/dtb_variant.py" "$O/sm8475-xiaomi-thor-614b.dtb" "$O/thor-614noram.dtb" \
	--drop /reserved-memory/ramoops@a7000000 >/dev/null
BOOTARGS="$BASE" bash "$S/E4_build_logdump.sh" \
	"$O/boot/Image-thor-614" "$S/init_p83.c" 100 \
	"$O/thor-614noram.dtb" "$O/boot/thor-bnoram6.img" >/dev/null 2>&1
ls -l "$O/boot/thor-bnoram6.img"
echo "built bnoram bnoram6"