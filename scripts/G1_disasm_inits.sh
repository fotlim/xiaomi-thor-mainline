#!/bin/bash
S=/mnt/f/thor/work/dts-mainline/scripts
W=/tmp/probe
rm -rf $W; mkdir -p $W
CC=aarch64-linux-gnu-gcc
for p in p1 p2 p3; do
  $CC -nostdlib -static -O2 -fno-stack-protector -o $W/$p "$S/init_$p.c" || exit 1
  echo "########## $p  ($(stat -c%s $W/$p) 字节) ##########"
  aarch64-linux-gnu-objdump -d $W/$p | sed -n '/<_start>:/,$p'
  echo
done