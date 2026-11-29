#!/bin/bash
# 保住 bootloader 留下的时钟与稳压器（避免面板被断电），并打印 deferred 设备清单后停住
export BOOTARGS="console=tty0 loglevel=8 ignore_loglevel panic=10 iomem=relaxed clk_ignore_unused regulator_ignore_unused"
exec bash /mnt/f/thor/work/dts-mainline/scripts/E4_build_logdump.sh "$@"