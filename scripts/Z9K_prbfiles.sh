#!/bin/bash
K=/mnt/f/thor/work/kernels/linux-6.14
W=$K/kernel/printk

echo "=== files ==="
ls "$W"

echo
echo "=== prb_reserve / prb_commit location ==="
grep -n 'prb_reserve\|prb_commit\|_prb_write' "$W"/*.c "$W"/*.h 2>/dev/null | head -20

echo
echo "=== where a record can be left uncommitted ==="
grep -n -A20 'if (prb_reserve(.*&e, prb, r))' "$W/printk.c" 2>/dev/null | head -40