#!/bin/bash
# ZBU: 单独编译一下 init 探针，先抓语法/链接错误
S=/mnt/f/thor/work/dts-mainline/scripts
mkdir -p /home/builder/pbuild
aarch64-linux-gnu-gcc -nostdlib -static -O2 -fno-stack-protector -fno-builtin \
	-Wall -o /home/builder/pbuild/p122 "$S/init_p122.c" 2>&1 | head -40
ls -l /home/builder/pbuild/p122