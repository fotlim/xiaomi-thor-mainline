#!/bin/bash
# arm64 是否支持 builtin dtb / 从镜像自带的 DT（零写分区就能用我们的 DT 的路子）
set -o pipefail
K=/home/builder/thor-mainline/linux
cd "$K" || exit 1

echo "=== builtin_dtb 相关符号 ==="
grep -rn "builtin_dtb\|__dtb_start\|dtb_start" arch/arm64/ drivers/of/*.c drivers/of/Kconfig include/linux/of_fdt.h 2>/dev/null | head -20

echo
echo "=== arm64 的 setup_machine_fdt / 初始 DT 取自哪里 ==="
grep -rn "setup_machine_fdt\|__fdt_pointer" arch/arm64/kernel/setup.c arch/arm64/include/asm/setup.h 2>/dev/null | head -10

echo
echo "=== GENERIC_BUILTIN_DTB 被哪些 arch 选中 ==="
grep -rn "GENERIC_BUILTIN_DTB\|select BUILTIN_DTB" arch/*/Kconfig* arch/*/*/Kconfig* drivers/of/Kconfig 2>/dev/null | head -10