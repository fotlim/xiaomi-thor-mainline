#!/bin/bash
# 浅克隆 sm8450-mainline/linux（next-new 分支）到 WSL 家目录
set -o pipefail
cd /home/builder || exit 1
mkdir -p thor-mainline && cd thor-mainline || exit 1

if [ ! -d linux/.git ]; then
  echo "[clone] start $(date -Is)"
  git clone --depth 1 --single-branch -b next-new --no-tags \
      https://github.com/sm8450-mainline/linux linux
  echo "[clone] exit=$?"
fi

echo "[clone] size: $(du -sh linux 2>/dev/null | cut -f1)"
echo "[clone] head: $(git -C linux log --oneline -1 2>&1)"
echo "[clone] branch: $(git -C linux rev-parse --abbrev-ref HEAD 2>&1)"
ls -1 linux/arch/arm64/boot/dts/qcom/ 2>/dev/null | grep -iE 'sm8475|sm8450' | head -40