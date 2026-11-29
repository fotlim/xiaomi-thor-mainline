#!/bin/bash
K=/mnt/f/thor/work/kernels/linux-6.14
echo "=== 现有构建产物 ==="
ls -l "$K/vmlinux" "$K/arch/arm64/boot/Image" 2>&1 | head
echo "=== .o 数量 ==="
find "$K" -name '*.o' | wc -l
echo "=== .config ==="
ls -l "$K/.config"
echo "=== 目录大小 ==="
du -sh "$K" 2>/dev/null