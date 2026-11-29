#!/bin/bash
F=/mnt/f/thor/work/kernels/linux-6.14/kernel/printk/printk.c
echo "=== _prb_write (around line 1136) ==="
sed -n '1120,1180p' "$F"
echo
echo "=== all prb_commit / prb_final_commit call sites ==="
grep -n 'prb_commit\|prb_final_commit\|prb_reserve' "$F"