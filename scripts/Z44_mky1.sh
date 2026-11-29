#!/bin/bash
# Y1：内核仍用「不带 PINCTRL_SM8475」的 Image-thor-step，
#     DTB 里把 tlmm 的 compatible 改成 qcom,sm8450-tlmm（让 tlmm 用 sm8450 驱动 probe）。
# 判据（init_p37 会用 panic 时刻上报）：
#   ~30s              -> SError 崩
#   T+20 (60..102s)   -> 没崩，但 /dev/sda 没出来
#   ~220s             -> 没崩，且 UFS 起来了
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
export BOOTARGS='console=tty0 loglevel=7 panic=10 iomem=relaxed'

echo "=== 确认 var-x3.dtb 里 tlmm 的 compatible ==="
dtc -q -I dtb -O dts "$O/var-x3.dtb" -o /tmp/x3.dts
python3 - <<'PY'
import re
lines = open('/tmp/x3.dts').read().split('\n')
for i, l in enumerate(lines):
    if 'pinctrl@f100000 {' in l:
        for j in range(i, min(i+6, len(lines))):
            print(lines[j])
        break
PY

echo "=== 打 y1 镜像 ==="
bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-step" "$S/init_p37.c" 400 \
  "$O/var-x3.dtb" "$O/boot/thor-y1.img" 7 2>&1 | tail -2
ls -l "$O/boot/thor-y1.img"
printf 'y1\n' > "$O/probes.txt"