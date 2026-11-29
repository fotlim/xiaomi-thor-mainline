#!/bin/bash
# ZBK: 6.13-next 的配置 vs 6.14 的配置 —— 只看空闲/定时/RCU/中断相关
C13=/home/builder/thor-mainline/linux/build/.config
echo "=== 找 6.14 的 .config ==="
for p in /mnt/f/thor/work/kernels/linux-6.14/.config \
         /mnt/f/thor/work/kernels/linux-6.14/build/.config \
         /dev/shm/linux-6.14/.config \
         /dev/shm/k614/.config; do
	if [ -f "$p" ]; then echo "FOUND $p"; C14="$p"; break; fi
done
if [ -z "$C14" ]; then
	echo "没找到，列出候选"
	find /mnt/f/thor/work/kernels/linux-6.14 -maxdepth 3 -name '.config' 2>/dev/null | head
	ls -d /dev/shm/* 2>/dev/null | head -20
	exit 0
fi
FILT='CONFIG_NO_HZ|CONFIG_HZ|CONFIG_HIGH_RES|CONFIG_TICK|CONFIG_CPU_IDLE|CONFIG_ARM_PSCI|CONFIG_PM_GENERIC|CONFIG_RCU_|CONFIG_PREEMPT|CONFIG_MIGRATION|CONFIG_SCHED_|CONFIG_IRQ_FORCED|CONFIG_GENERIC_CLOCKEVENTS|CONFIG_CLOCKSOURCE|CONFIG_ARCH_TIMER|CONFIG_ARM_ARCH_TIMER|CONFIG_ARM_GIC|CONFIG_ITS|CONFIG_DEBUG_|CONFIG_LOCK|CONFIG_PROVE'
echo "=== 6.13-next 独有/不同 ==="
diff <(grep -E "$FILT" "$C13" | sort) <(grep -E "$FILT" "$C14" | sort)