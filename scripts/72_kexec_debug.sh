#!/bin/bash
set -o pipefail
K=/home/builder/thor-mainline/linux
O=/home/builder/thor-mainline/build-slim
cd "$K" || exit 1

echo "=== .config 里所有 KEXEC 项 ==="
grep -n 'KEXEC' "$O/.config"
echo
echo "=== ARCH_SUPPORTS_KEXEC 定义 ==="
grep -rn -A4 '^config ARCH_SUPPORTS_KEXEC$' arch/Kconfig | head -8
grep -rn 'ARCH_SUPPORTS_KEXEC' arch/arm64/Kconfig | head -5
echo
echo "=== 用老式 make menuconfig 的方式强开 ==="
./scripts/config --file "$O/.config" --enable KEXEC
make O="$O" ARCH=arm64 olddefconfig 2>&1 | tail -1
echo "--- 结果 ---"
grep -n 'KEXEC' "$O/.config"