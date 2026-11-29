#!/bin/bash
# 重建：加载器失败会重启；第二级停 30 秒再重启（两个信号都变成"时间"）
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out

# stage2 改成停 30 秒
sed -i 's/sleep_s(45)/sleep_s(30)/; s/45 s 后自动重启/30 s 后自动重启/' "$S/58_stage2_init.c"

bash "$S/67_build_barekexec3.sh" 2>&1 | grep -E 'stage2 initramfs|Image |gcc exit|initramfs\(|wrote /mnt'
bash "$S/75_pack_slimkexec.sh" 2>&1 | grep -E 'final image|ARMd'