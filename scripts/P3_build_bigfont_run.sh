#!/bin/bash
# 大字体内核 + 打印 deferred 清单后停住
export BOOTARGS="console=tty0 loglevel=8 ignore_loglevel panic=10 iomem=relaxed fbcon=font:TER16x32"
exec bash /mnt/f/thor/work/dts-mainline/scripts/E4_build_logdump.sh "$@"