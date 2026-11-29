#!/bin/bash
# 只让内核打印警告/错误（loglevel=4，不加 ignore_loglevel），便于一屏看清
export BOOTARGS="console=tty0 loglevel=4 panic=10 iomem=relaxed"
exec bash /mnt/f/thor/work/dts-mainline/scripts/E4_build_logdump.sh "$@"