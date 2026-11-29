#!/bin/bash
# 瘦内核 stage1：只留 ARM64 核心 + PSCI/GIC/timer + initramfs + kexec，不编任何设备驱动
set -o pipefail
K=/home/builder/thor-mainline/linux
O=/home/builder/thor-mainline/build-slim
S=/mnt/f/thor/work/dts-mainline/scripts
cd "$K" || exit 1
mkdir -p "$O"

echo "=== tinyconfig ==="
make O="$O" ARCH=arm64 tinyconfig 2>&1 | tail -2

echo "=== 打开必需项 ==="
./scripts/config --file "$O/.config" \
  -e BINFMT_ELF -e BLK_DEV_INITRD -e RD_GZIP -e RD_CPIO \
  -e DEVTMPFS -e DEVTMPFS_MOUNT -e PROC_FS -e SYSFS \
  -e KEXEC -e SMP \
  -e ARM_PSCI_FW -e ARM_GIC -e ARM_GIC_V3 -e ARM_ARCH_TIMER \
  -e PRINTK -e TTY \
  -e ARM64_4K_PAGES -d ARM64_64K_PAGES -d ARM64_16K_PAGES \
  -e ARM64_PA_BITS_48 -d ARM64_PA_BITS_52

echo "=== 制定最终配置 ==="
make O="$O" ARCH=arm64 olddefconfig 2>&1 | tail -2
echo "--- 关键项 ---"
grep -E '^CONFIG_(ARM64|MMU|SMP|BINFMT_ELF|BLK_DEV_INITRD|RD_GZIP|DEVTMPFS|PROC_FS|SYSFS|KEXEC|KEXEC_CORE|ARM_PSCI_FW|ARM_GIC|ARM_GIC_V3|ARM_ARCH_TIMER|OF|PRINTK|TTY|ARM64_PA_BITS|ARM64_VA_BITS)' "$O/.config"

echo "=== 编译 Image ==="
export ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu-
time make O="$O" ARCH=arm64 -j"$(nproc)" Image 2>&1 | tail -12
ls -la "$O/arch/arm64/boot/Image" 2>/dev/null