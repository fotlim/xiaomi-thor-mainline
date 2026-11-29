#!/bin/bash
# 让 deferred 清单在 initcall 结束后 1 秒就打印（赶在面板熄灭前）
export BOOTARGS="console=tty0 loglevel=8 ignore_loglevel panic=10 iomem=relaxed deferred_probe_timeout=1"
exec bash /mnt/f/thor/work/dts-mainline/scripts/E4_build_logdump.sh "$@"