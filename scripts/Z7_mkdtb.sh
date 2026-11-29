#!/bin/bash
set -e
O=/mnt/f/thor/work/dts-mainline/out
cd "$O"

echo "=== 各自删一个试试，看哪个路径存在 ==="
try() {
  local dst="$1"; shift
  if python3 /mnt/f/thor/work/dts-mainline/scripts/dtb_variant.py \
      "$O/sm8475-xiaomi-thor.dtb" "$dst" "$@" 2>&1 | tail -2; then
    echo "OK -> $dst ($(stat -c%s "$dst" 2>/dev/null || echo missing))"
  fi
}

try "$O/thor-a.dtb" --drop /soc@0/rsc@17a00000/regulators-1/ldo9
ls -l "$O/thor-a.dtb" 2>/dev/null || echo "缺失 thor-a.dtb"