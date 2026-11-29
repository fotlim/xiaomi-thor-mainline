#!/bin/bash
S=/mnt/f/thor/work/dts-mainline/scripts
W=/tmp/wdtest
rm -rf $W; mkdir -p $W
cd $W || exit 1
echo "=== 编译 -DWD_SECONDS=150，检查 .data ==="
aarch64-linux-gnu-gcc -c -O2 -o t.o "$S/loader/loader.c" -DACT=7 -DWD_SECONDS=150 \
  -ffreestanding -fno-builtin -fno-stack-protector \
  -mgeneral-regs-only -march=armv8-a -mno-outline-atomics -fno-pic -fno-common
aarch64-linux-gnu-readelf -x .data t.o | head -5
echo
echo "=== loader.c 关键行 ==="
grep -n "WD_SECONDS\|wd_seconds" "$S/loader/loader.c"
echo
echo "=== 当前 D1 构建出来的 initrdexp 头部时间戳 ==="
ls -l /home/builder/thor-mainline/initrdexp/*.o /home/builder/thor-mainline/initrdexp/stage0.bin 2>/dev/null