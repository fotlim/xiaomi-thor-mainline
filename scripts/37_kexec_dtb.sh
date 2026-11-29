#!/bin/bash
# arm64 kexec 到底怎么把 DTB 交给下一个内核
set -o pipefail
K=/home/builder/thor-mainline/linux
cd "$K" || exit 1

echo "=== machine_kexec.c 里和 dtb 相关的行 ==="
grep -n "dtb\|dt_" arch/arm64/kernel/machine_kexec.c | head -20
echo
echo "=== kexec.h 里的 arch 结构 ==="
sed -n '1,60p' arch/arm64/include/asm/kexec.h | grep -n "dtb\|struct kimage_arch" -A6
echo
echo "=== 谁调用 of_kexec_alloc_and_setup_fdt（kexec_file 用） ==="
grep -rn "of_kexec_alloc_and_setup_fdt" --include=*.c . 2>/dev/null | head
echo
echo "=== KEXEC_FILE 的 DT 来源（arm64 kexec_image.c） ==="
grep -n "dtb\|fdt" arch/arm64/kernel/kexec_image.c 2>/dev/null | head -15