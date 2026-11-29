#!/bin/bash
F=/mnt/f/thor/work/kernels/linux-6.14/kernel/printk/printk.c

echo "=== _prb_write ==="
sed -n '/^void _prb_write/,/^}/p' "$F" | head -40

echo
echo "=== prb_reserve ==="
sed -n '/^int prb_reserve/,/^}/p' "$F" | head -50

echo
echo "=== prb_commit ==="
sed -n '/^void prb_commit/,/^}/p' "$F" | head -30