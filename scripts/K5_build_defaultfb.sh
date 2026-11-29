#!/bin/bash
# 不给 fbcon 指定字体（避免控制台坏掉），全量日志
export BOOTARGS="console=tty0 loglevel=8 ignore_loglevel panic=10 iomem=relaxed"
exec bash /mnt/f/thor/work/dts-mainline/scripts/E4_build_logdump.sh "$@"