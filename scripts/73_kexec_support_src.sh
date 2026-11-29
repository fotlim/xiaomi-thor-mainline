#!/bin/bash
set -o pipefail
K=/home/builder/thor-mainline/linux
SLIM=/home/builder/thor-mainline/build-slim
FULL=/home/builder/thor-mainline/linux/build
cd "$K" || exit 1

echo "=== 谁 select ARCH_SUPPORTS_KEXEC ==="
grep -rn 'ARCH_SUPPORTS_KEXEC\b' arch/arm64/ kernel/ arch/Kconfig | grep -v KEXEC_FILE | head -10
echo
echo "=== arch/Kconfig 里的定义 ==="
sed -n '1535,1560p' arch/Kconfig
echo
echo "=== 完整内核 config 里的这几项（对照）==="
grep -n 'KEXEC' "$FULL/.config" | head
echo
echo "=== 瘦内核 config 里 ARCH_SUPPORTS_KEXEC（不带 _FILE）==="
grep -n 'ARCH_SUPPORTS_KEXEC' "$SLIM/.config"