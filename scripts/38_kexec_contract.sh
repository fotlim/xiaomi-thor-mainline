#!/bin/bash
# 摸清 arm64 legacy kexec_load 的约定：dtb_mem 从哪来、要不要 purgatory
set -o pipefail
K=/home/builder/thor-mainline/linux
cd "$K" || exit 1

echo "=== dtb_mem 是谁设置的 ==="
grep -rn "dtb_mem" arch/arm64/ kernel/ include/ 2>/dev/null | head -20

echo
echo "=== machine_kexec() 附近（arm64） ==="
sed -n '170,205p' arch/arm64/kernel/machine_kexec.c

echo
echo "=== arm64 有没有 fork 系统调用 ==="
grep -rn "__ARCH_WANT_SYS_FORK\|__NR_fork" arch/arm64/include/asm/unistd*.h 2>/dev/null | head -5
echo "（arm64 走 asm-generic，fork 由 glibc 用 clone 实现）"

echo
echo "=== 内核里 kexec_load 的入口 ==="
grep -rn "SYSCALL_DEFINE4(kexec_load" kernel/kexec.c