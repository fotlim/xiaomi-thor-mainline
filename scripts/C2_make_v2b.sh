#!/bin/bash
# 生成一组二分用的 DTB 变体（都带 panic=10）
set -o pipefail
O=/mnt/f/thor/work/dts-mainline/out
S=/mnt/f/thor/work/dts-mainline/scripts
BA="console=tty0 loglevel=8 ignore_loglevel panic=10"

echo "=== V2b: 删 chosen/framebuffer + panic=10 ==="
python3 "$S/dtb_variant.py" "$O/sm8475-xiaomi-thor.dtb" "$O/thor-v2b-nofb.dtb" \
  --drop /chosen/framebuffer@b8000000 \
  --set "/chosen/bootargs=$BA" || exit 1

echo
echo "=== V3: 只改 bootargs（对照组，已存在则重建）==="
python3 "$S/dtb_variant.py" "$O/sm8475-xiaomi-thor.dtb" "$O/thor-v3-panic.dtb" \
  --set "/chosen/bootargs=$BA" || exit 1

echo
echo "=== 回读 V2b ==="
dtc -q -I dtb -O dts "$O/thor-v2b-nofb.dtb" 2>/dev/null | sed -n '/chosen {/,/^\t};/p' | head -10