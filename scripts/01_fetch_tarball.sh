#!/bin/bash
# 用镜像 tarball 代替 git clone（github 直连太慢），落到 WSL ext4 家目录
set -o pipefail
mkdir -p /home/builder/thor-mainline
cd /home/builder/thor-mainline || exit 1
rm -rf linux linux.tar.gz linux-next-new
URL="https://gh-proxy.com/https://github.com/sm8450-mainline/linux/archive/refs/heads/next-new.tar.gz"
echo "[dl] start $(date -Is)"
curl -L --retry 3 --retry-delay 3 -o linux.tar.gz "$URL"
echo "[dl] exit=$? size=$(stat -c%s linux.tar.gz 2>/dev/null) bytes  $(date -Is)"
tar -xzf linux.tar.gz
echo "[tar] exit=$?"
mv linux-next-new linux
echo "[tar] size=$(du -sh linux 2>/dev/null | cut -f1)"
ls linux/arch/arm64/boot/dts/qcom/ 2>/dev/null | grep -iE 'sm8475|sm8450' | head -40
echo "[done] $(date -Is)"