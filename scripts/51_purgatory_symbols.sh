#!/bin/bash
# 看 purgatory 的符号偏移与重定位类型（决定裸机加载器要做什么）
set -o pipefail
D=/home/builder/thor-mainline/kexec/kexec-tools-2.0.29
P=$D/purgatory/purgatory.ro.sym
cd "$D" || exit 1

echo "=== 关键符号偏移 ==="
aarch64-linux-gnu-readelf -sW "$P" 2>/dev/null | grep -E 'arm64_kernel_entry|arm64_dtb_addr|arm64_sink|purgatory_start|purgatory$' | head -10

echo
echo "=== 重定位表（全部） ==="
aarch64-linux-gnu-readelf -rW "$P" 2>/dev/null | head -40

echo
echo "=== 节布局 ==="
aarch64-linux-gnu-readelf -SW "$P" 2>/dev/null | grep -E 'Nr|\.text|\.data|\.rodata|\.bss' | head -12

echo
echo "=== 是否还有绝对地址重定位（ABS64） ==="
aarch64-linux-gnu-readelf -rW "$P" 2>/dev/null | grep -c 'R_AARCH64_ABS64'
aarch64-linux-gnu-readelf -rW "$P" 2>/dev/null | awk '{print $3}' | sort | uniq -c