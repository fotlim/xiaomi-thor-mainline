#!/bin/bash
# 重打三个二分变体，看门狗 400 秒（> panic=300），保证三种结局可区分：
#   ~30s  = SError 直接复位      ~300s = 普通 panic 后重启      ~400s = 没崩
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
export BOOTARGS='console=tty0 loglevel=7 panic=300 iomem=relaxed'
IMG="$O/boot/Image-thor-pin"

for v in ctl x1 x2; do
  echo "=== rebuild $v ==="
  bash "$S/E4_build_logdump.sh" "$IMG" "$S/init_p7.c" 400 "$O/var-$v.dtb" "$O/boot/thor-$v.img" 7 >/dev/null 2>&1
  ls -l "$O/boot/thor-$v.img"
done