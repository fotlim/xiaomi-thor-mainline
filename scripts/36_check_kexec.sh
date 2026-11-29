#!/bin/bash
# 查内核是否有 kexec 能力（下一步"先用厂商 DT 启动 → 再 kexec 换我们的 DT"的关键前提）
set -o pipefail
cd /home/builder/thor-mainline/linux || exit 1
echo "=== kexec 相关配置 ==="
grep -E '^CONFIG_(KEXEC|KEXEC_FILE|KEXEC_SIG|KEXEC_SIG_FORCE|KEXEC_CORE|KEXEC_IMAGE_VERIFY_SIG|CRASH_DUMP|PROC_KCORE)=' build/.config || echo "(全部未设置)"
echo
echo "=== 内核源码里 arm64 kexec 的支持点 ==="
grep -rn "kexec_load\|machine_kexec" arch/arm64/kernel/machine_kexec.c 2>/dev/null | head -5
echo
echo "=== 如果没开，打开需要这些 ==="
grep -n -A6 '^config KEXEC$' arch/Kconfig 2>/dev/null | head -12