#!/bin/bash
set -o pipefail
K=/home/builder/thor-mainline/linux
O=/home/builder/thor-mainline/build-slim
cd "$K" || exit 1

echo "=== 当前 KEXEC ==="
grep -E 'KEXEC' "$O/.config" || echo "(没有 KEXEC 相关项)"
echo
echo "=== KEXEC 的依赖定义 ==="
sed -n '/^config KEXEC$/,/^config /p' kernel/Kconfig.kexec 2>/dev/null | head -20
echo
echo "=== VA/PA bits ==="
grep -E '^CONFIG_ARM64_(VA|PA)_BITS' "$O/.config"
echo
echo "=== 试着打开 KEXEC + 固定 VA_BITS=48 ==="
./scripts/config --file "$O/.config" -e KEXEC -e KEXEC_FILE 2>/dev/null
./scripts/config --file "$O/.config" -e ARM64_VA_BITS_48 -d ARM64_VA_BITS_52 2>/dev/null
make O="$O" ARCH=arm64 olddefconfig 2>&1 | tail -1
grep -E '^CONFIG_(KEXEC|KEXEC_CORE|KEXEC_FILE|ARM64_VA_BITS|ARM64_PA_BITS)' "$O/.config"
echo
echo "=== 如果 KEXEC 还是没有，看它被谁挡住 ==="
./scripts/config --file "$O/.config" -e KEXEC 2>&1
grep -n 'depends on\|select' kernel/Kconfig.kexec | sed -n '1,20p'