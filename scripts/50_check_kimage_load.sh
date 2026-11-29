#!/bin/bash
# 内核 legacy kexec_load 是怎么把数据放进目标物理地址的（决定我们能不能自己选地址）
set -o pipefail
K=/home/builder/thor-mainline/linux
cd "$K" || exit 1
echo "=== kimage_load_normal_segment / kimage_alloc_page ==="
grep -n "kimage_load_normal_segment\|kimage_alloc_page\|kimage_load_segment" kernel/kexec_core.c | head
echo
sed -n '/^static int kimage_load_normal_segment/,/^}/p' kernel/kexec_core.c | head -80