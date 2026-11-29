#!/bin/bash
# ZBL: 6.13-next 与 6.14 的"空闲/定时/PSCI"相关文件差异统计
A=/home/builder/thor-mainline/linux
B=/mnt/f/thor/work/kernels/linux-6.14
for f in kernel/sched/idle.c \
	 arch/arm64/kernel/idle.c \
	 drivers/cpuidle/cpuidle-psci.c \
	 drivers/cpuidle/cpuidle.c \
	 drivers/firmware/psci/psci.c \
	 drivers/clocksource/arm_arch_timer.c \
	 kernel/time/tick-broadcast.c \
	 kernel/time/tick-sched.c \
	 kernel/rcu/tree.c \
	 arch/arm64/kernel/smp.c \
	 drivers/irqchip/irq-gic-v3.c \
	 kernel/printk/printk.c ; do
	[ -f "$A/$f" ] || { printf '%-46s (6.13 缺)\n' "$f"; continue; }
	[ -f "$B/$f" ] || { printf '%-46s (6.14 缺)\n' "$f"; continue; }
	n=$(diff -u "$A/$f" "$B/$f" | grep -cE '^[+-][^+-]')
	printf '%-46s 差异行 %s\n' "$f" "$n"
done