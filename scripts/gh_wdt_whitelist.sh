#!/bin/bash
K=/mnt/f/thor/work/kernels/linux-6.14
echo "=== 本机 6.14 qcom_scm 是否有 gunyah watchdog ==="
grep -n 'gunyah' "$K/drivers/firmware/qcom/qcom_scm.c" 2>/dev/null | head
grep -rn 'gh-watchdog\|gunyah' "$K/drivers/firmware/qcom/"*.c 2>/dev/null | head
echo "(空=没有)"
echo
echo "=== vendor live-DT 里 reserved-memory 全表（这些是本 VM 可见的保留内存）==="
L=/tmp/livedt/reserved-memory
ls "$L" 2>/dev/null | head -60
echo
echo "=== 其中 label/reg 可读的几个 ==="
for d in "$L"/*/; do
  n=$(basename "$d")
  reg=$(xxd -p "$d/reg" 2>/dev/null | tr -d '\n')
  nm=$(tr -d '\0' < "$d/label" 2>/dev/null)
  [ -n "$reg" ] && echo "$n  reg=0x$reg"
done 2>/dev/null | head -40