#!/bin/bash
# 打开 PM_SLEEP_SMP（KEXEC 的前置）→ KEXEC → 重编瘦内核
set -o pipefail
K=/home/builder/thor-mainline/linux
O=/home/builder/thor-mainline/build-slim
cd "$K" || exit 1

./scripts/config --file "$O/.config" -e PM -e SUSPEND -e KEXEC
make O="$O" ARCH=arm64 olddefconfig 2>&1 | tail -1
echo "=== 关键项 ==="
grep -E '^CONFIG_(PM|SUSPEND|PM_SLEEP|PM_SLEEP_SMP|ARCH_SUPPORTS_KEXEC|KEXEC|KEXEC_CORE|ARM64_VA_BITS)=' "$O/.config"

echo "=== 重编 Image ==="
export ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu-
make O="$O" ARCH=arm64 -j"$(nproc)" Image 2>&1 | tail -6
ls -la "$O/arch/arm64/boot/Image"