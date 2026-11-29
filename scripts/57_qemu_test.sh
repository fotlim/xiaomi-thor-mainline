#!/bin/bash
# 在 QEMU 里跑同一套内核 + initramfs，把串口输出抓下来（终于能看见 panic 了）
set -o pipefail
O=/mnt/f/thor/work/dts-mainline/out
IR=/home/builder/thor-mainline/barekexec/ir.cpio.gz
LOG=/mnt/f/thor/work/dts-mainline/out/qemu-barekexec.log

echo "=== QEMU 启动（60 秒超时）==="
timeout 60 qemu-system-aarch64 \
    -machine virt -cpu cortex-a57 -m 2048 \
    -nographic -no-reboot \
    -kernel "$O/boot/Image-thor" \
    -initrd "$IR" \
    -append "console=ttyAMA0 loglevel=8 ignore_loglevel panic=-1" \
    > "$LOG" 2>&1
echo "qemu exit=$?"
echo
echo "=== 最后 60 行 ==="
tail -60 "$LOG"