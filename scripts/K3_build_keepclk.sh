#!/bin/bash
# 加 clk_ignore_unused（保住 bootloader 留下的显示时钟），全量日志 + 停住不重启
export BOOTARGS="console=tty0 loglevel=8 ignore_loglevel panic=10 iomem=relaxed clk_ignore_unused"
exec bash /mnt/f/thor/work/dts-mainline/scripts/E4_build_logdump.sh "$@"