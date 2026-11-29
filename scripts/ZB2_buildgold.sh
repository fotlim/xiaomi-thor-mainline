#!/bin/bash
# ZB2: 把"看门狗核"从 CPU1(小核，和引导核 CPU0 同一个簇、共享 L2)
#      搬到 大核/超大核(自己的簇)，看随机冻死是否消失。
#
# 事实：loader 现在抢的是 0x100 = CPU1，正好和 CPU0 同簇；
#       内核日志也确是 "psci: failed to boot CPU1 (-22)"。
# 假设：跨簇就没干扰；若仍然冻，说明是"EL1 有个裸核在空转"本身。
#
# zbg1 : WD 目标 0x700 -> 0x600 -> 0x500 -> 0x400（超大核优先，再大核）
# zbnwd: -DNOWD，一个核都不抢（终极对照；挂死需要长按电源键）
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BASE="console=tty0 loglevel=8 ignore_loglevel panic=10 iomem=relaxed"
GOLD="-DWD_MPIDR0=0x700UL -DWD_MPIDR1=0x600UL -DWD_MPIDR2=0x500UL -DWD_MPIDR3=0x400UL"

build_one() {
	local name=$1 xflags=$2
	BOOTARGS="$BASE" EXTRA_LOADER_CFLAGS="$xflags" bash "$S/E4_build_logdump.sh" \
		"$O/boot/Image-thor-step" "$S/init_p83.c" 90 \
		"$O/thor-nomap.dtb" "$O/boot/thor-$name.img" >/dev/null 2>&1
	if [ -f "$O/boot/thor-$name.img" ]; then
		echo "  OK $name  flags=[$xflags]"
	else
		echo "  FAIL $name"
	fi
}

build_one zbg1  "$GOLD"
build_one zbnwd "-DNOWD"
echo "built zbg1 zbnwd"