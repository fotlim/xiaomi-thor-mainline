#!/bin/bash
# 交叉编译静态 aarch64 kexec-tools
set -o pipefail
W=/home/builder/thor-mainline/kexec
cd "$W" || exit 1
rm -rf kexec-tools-2.0.29
tar xf kexec-src.tar
cd kexec-tools-2.0.29 || exit 1

export CC=aarch64-linux-gnu-gcc
export LDFLAGS="-static"
export CFLAGS="-O2 -static -fno-stack-protector"
export CPPFLAGS=""

echo "=== configure ==="
./configure --host=aarch64-linux-gnu --disable-docs --without-x --disable-nls \
    --prefix=/usr 2>&1 | tail -15
echo "configure exit=$?"

echo "=== make ==="
make -j"$(nproc)" 2>&1 | tail -25
echo "make exit=$?"
ls -la build/sbin/kexec 2>/dev/null || find . -name kexec -type f | head -5
file build/sbin/kexec 2>/dev/null