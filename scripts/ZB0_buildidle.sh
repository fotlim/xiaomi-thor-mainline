#!/bin/bash
# ZB0: 空闲冻结的第一个"嫌疑犯"测试
#
# 观察（重新按 T+13.6 / WD+10.7 精确解码）：
#   s10 s20 s30 s40 t15x30 t30x30 final vw2  -> 正常
#   t2x10 t2x20 t1x30(?) t5x30 t25x30 s60 s90 s120 nhz1..3 -> 挂死
#   同一 T 值两种结果都有 => 随机 ~50%，与 T 无关。
#
# 嫌疑：DT 里 cpu idle-state 只有一档 power-down
#   arm,psci-suspend-param = <0x40000003>  (OSI, platform state 3)
#   local-timer-stop
# 早期日志里恰有 "psci: OSI mode supported" + "[Firmware Bug]: failed to set PC mode: -3(DENIED)"。
# => 空闲时 kernel 大量发 PSCI CPU_SUSPEND(state 3)，在 Gunyah 下随机卡死。
#
# 变体（全部 init_p83：两个 30s 睡眠，T=60，WD=90）：
#   zb90     : 对照，原 bootargs
#   zbidoff  : cpuidle.off=1  -> 不走 cpuidle，退回 wfi（不发 CPU_SUSPEND）
#   zbmc1    : maxcpus=1      -> 只剩 CPU0，排除多核 idle 协调
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BASE="console=tty0 loglevel=8 ignore_loglevel panic=10 iomem=relaxed"

build_one() {
	local name=$1 extra=$2
	BOOTARGS="$BASE $extra" bash "$S/E4_build_logdump.sh" \
		"$O/boot/Image-thor-step" "$S/init_p83.c" 90 \
		"$O/thor-nomap.dtb" "$O/boot/thor-$name.img" >/dev/null 2>&1
	if [ -f "$O/boot/thor-$name.img" ]; then
		echo "  OK $name  ($(stat -c%s "$O/boot/thor-$name.img") bytes)  args=[$extra]"
	else
		echo "  FAIL $name"
	fi
}

build_one zb90    ""
build_one zbidoff "cpuidle.off=1"
build_one zbmc1   "maxcpus=1"
echo "built zb90 zbidoff zbmc1"