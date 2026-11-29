#!/bin/bash
# 追查 /memory 节点到底去哪了
set -o pipefail
echo "=== 本地 dtb 反编译里所有 device_type = memory 的位置 ==="
grep -n 'device_type = "memory"' /tmp/local.dts
echo
echo "=== 这些位置往上找父节点 ==="
for ln in $(grep -n 'device_type = "memory"' /tmp/local.dts | cut -d: -f1); do
  echo "--- line $ln 上下文 ---"
  sed -n "$((ln-6)),$((ln+8))p" /tmp/local.dts
done
echo
echo "=== 预处理后的 dts 里 memory 节点 ==="
grep -n -A7 '^\tmemory {' /tmp/thor-local.pre.dts | head -20
echo
echo "=== 原始 dts 末尾是否被 cpp 保留 ==="
grep -n 'memory {' /mnt/f/thor/work/dts-mainline/out/local/thor-local.dts | head