#!/bin/bash
F=/mnt/f/thor/work/kernels/linux-6.14/kernel/printk/printk.c
echo "=== _printk / vprintk_store region (2240-2360) ==="
sed -n '2240,2360p' "$F"