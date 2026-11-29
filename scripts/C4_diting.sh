#!/bin/bash
K=/home/builder/thor-mainline/linux
O=/mnt/f/thor/work/dts-mainline/out
S=/mnt/f/thor/work/dts-mainline/scripts
D="$K/build/arch/arm64/boot/dts/qcom/sm8475-xiaomi-diting.dtb"

echo "=== diting DTB: /memory 与 /chosen ==="
dtc -q -I dtb -O dts "$D" 2>/dev/null | sed -n '/memory@/,/};/p' | head -20
echo "---"
dtc -q -I dtb -O dts "$D" 2>/dev/null | sed -n '/chosen {/,/^\t};/p' | head -16

echo
echo "=== 生成 diting+panic=10 变体 ==="
python3 "$S/dtb_variant.py" "$D" "$O/diting-panic.dtb" \
  --set '/chosen/bootargs=console=tty0 loglevel=8 ignore_loglevel panic=10' || exit 1

echo
echo "=== 回读 ==="
dtc -q -I dtb -O dts "$O/diting-panic.dtb" 2>/dev/null | sed -n '/chosen {/,/^\t};/p' | head -8