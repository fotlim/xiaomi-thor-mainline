#!/bin/bash
A=/home/builder/thor-mainline/linux
B=/mnt/f/thor/work/kernels/linux-6.14
for f in kernel/sched/idle.c kernel/time/tick-broadcast.c; do
	echo "===== $f ====="
	diff -u "$A/$f" "$B/$f" | sed -n '1,60p'
done
echo "===== irq-gic-v3.c 摘要 ====="
diff -u "$A/drivers/irqchip/irq-gic-v3.c" "$B/drivers/irqchip/irq-gic-v3.c" | grep -E '^[+-][^+-]' | head -60