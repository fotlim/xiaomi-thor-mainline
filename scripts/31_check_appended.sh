#!/bin/bash
# 查 arm64 是否能从内核镜像尾部取 DTB（appended DTB / built-in DTB）
set -o pipefail
K=/home/builder/thor-mainline/linux
cd "$K" || exit 1

echo "=== Kconfig 里和 appended/builtin dtb 相关的项 ==="
grep -rn -B2 -A8 'APPENDED_DTB\|BUILTIN_DTB' arch/arm64/Kconfig arch/arm64/Kconfig.platforms drivers/of/Kconfig 2>/dev/null | head -40

echo
echo "=== 内核代码里怎么找 appended dtb ==="
grep -rn 'appended\|__dtb_start\|dtb_start\|of_fdt_limit' arch/arm64/kernel/setup.c arch/arm64/mm/mmu.c 2>/dev/null | head -15
grep -rn 'CONFIG_ARM64_APPENDED_DTB' --include=*.c --include=*.h --include=Kconfig . 2>/dev/null | head -10

echo
echo "=== drivers/of/fdt.c 里的 FDT 选择顺序 ==="
grep -n 'of_fdt_init\|boot_params\|dtb_post\|initial_boot_params' drivers/of/fdt.c | head -20