#!/bin/bash
# 追查：① model "thor based on ..." 到底来自哪一份 dtb；② 真机 DT 里面板节点叫什么
set -o pipefail
SRC=/mnt/c/Users/user/Documents/deepseek-harness/安卓开发/thor-woa/raw
DEV=/mnt/f/thor/work/dts-mainline/dt/device

echo "=== 哪些 dtb 里含 'thor based on' ==="
for f in "$SRC"/vb_*.dtb "$SRC"/dtbo_*.dtb; do
  if strings -a "$f" 2>/dev/null | grep -q 'thor based on'; then
    echo "  HIT $(basename "$f")"
  fi
done
echo "(以上会扫 92 份 dtbo + 14 份 base)"

echo
echo "=== 真机 DT 里的面板/显示相关 ==="
grep -oE 'qcom,mdss_dsi_[a-z0-9_]+' "$DEV/thor-fdt.dts" | sort -u | head -20
echo "--- l1_38 直接搜 ---"
grep -c 'l1_38' "$DEV/thor-fdt.dts"
echo "--- mdss 节点 ---"
grep -nE 'mdss|dsi_phy|panel' "$DEV/thor-fdt.dts" | head -20

echo
echo "=== 真机 DT 里 model 出现的所有位置 ==="
grep -n 'thor based on' "$DEV/thor-fdt.dts" | head