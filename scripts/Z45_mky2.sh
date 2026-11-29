#!/bin/bash
# Y2：tlmm 保持不 probe（不崩），但删掉 ufshc 的 reset-gpios，让 UFS 不再依赖 tlmm。
# 判据（init_p37 编码）：
#   ~30s            -> 还是崩
#   60..102s        -> 没崩，但 /dev/sda 没出来（会在某个 THORSTEP 卡住）
#   ~220s           -> 没崩，且 UFS 起来了
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
export BOOTARGS='console=tty0 loglevel=7 panic=10 iomem=relaxed'

python3 "$S/dtb_variant.py" "$O/thor-ramoops.dtb" "$O/var-y2.dtb" \
  --del /soc@0/ufshc@1d84000/reset-gpios || exit 1

echo "=== 确认 reset-gpios 已消失、tlmm compatible 仍是 sm8475 ==="
dtc -q -I dtb -O dts "$O/var-y2.dtb" -o /tmp/y2.dts
grep -c 'reset-gpios' /tmp/y2.dts || true
grep -n -A1 'pinctrl@f100000 {' /tmp/y2.dts | head -3

bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-step" "$S/init_p37.c" 400 \
  "$O/var-y2.dtb" "$O/boot/thor-y2.img" 7 2>&1 | tail -2
printf 'y2\n' > "$O/probes.txt"
ls -l "$O/boot/thor-y2.img"