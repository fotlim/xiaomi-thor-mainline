#!/bin/bash
# 编 thor 用主线内核 Image（defconfig + 打开 simple-framebuffer/fbcon）
set -o pipefail
K=/home/builder/thor-mainline/linux
cd "$K" || exit 1
export ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu-

echo "[cfg] 打开 DRM / simpledrm / fbcon（simple-framebuffer 出画面靠它们，必须是 =y）"
./scripts/config --file build/.config -e DRM
./scripts/config --file build/.config -e DRM_SIMPLEDRM
./scripts/config --file build/.config -e DRM_FBDEV_EMULATION
./scripts/config --file build/.config -e FRAMEBUFFER_CONSOLE
./scripts/config --file build/.config -e FRAMEBUFFER_CONSOLE_DETECT_PRIMARY
make O=build olddefconfig >/dev/null 2>&1
grep -E '^CONFIG_(DRM|DRM_SIMPLEDRM|DRM_FBDEV_EMULATION|FRAMEBUFFER_CONSOLE|FB)=' build/.config

echo "[build] 开始 $(date +%H:%M:%S)"
time make O=build -j"$(nproc)" Image 2>&1 | tail -15
echo "[build] exit=$?  $(date +%H:%M:%S)"
ls -la build/arch/arm64/boot/Image
mkdir -p /mnt/f/thor/work/dts-mainline/out/boot
cp build/arch/arm64/boot/Image /mnt/f/thor/work/dts-mainline/out/boot/Image-thor
echo "[build] 拷贝完成"