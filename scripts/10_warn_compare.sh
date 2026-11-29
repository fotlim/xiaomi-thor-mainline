#!/bin/bash
# 基线对比：diting 与 thor 两份 dtb 的 dtc 警告，证明警告来自平台 dtsi 而非本文件
set -o pipefail
K=/home/builder/thor-mainline/linux
cd "$K" || exit 1
export ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu-
make O=build -j"$(nproc)" qcom/sm8475-xiaomi-diting.dtb >/dev/null 2>&1
D=/mnt/f/thor/work/dts-mainline/out
build/scripts/dtc/dtc -I dtb -O dts build/arch/arm64/boot/dts/qcom/sm8475-xiaomi-diting.dtb -o /tmp/diting-mine.dts 2>/tmp/diting-mine.err
echo "diting warnings: $(grep -c Warning /tmp/diting-mine.err)"
echo "thor   warnings: $(grep -c Warning "$D/thor-mine.err")"
echo "=== diting warning kinds ==="
grep -o 'Warning ([a-z_]*):' /tmp/diting-mine.err | sort | uniq -c
echo "=== thor warning kinds ==="
grep -o 'Warning ([a-z_]*):' "$D/thor-mine.err" | sort | uniq -c
echo "=== thor-only warning lines (diff) ==="
grep 'Warning' "$D/thor-mine.err" | sed 's/^[^:]*: //' | sort > /tmp/thor-w.txt
grep 'Warning' /tmp/diting-mine.err | sed 's/^[^:]*: //' | sort > /tmp/diting-w.txt
comm -23 /tmp/thor-w.txt /tmp/diting-w.txt | head -10
echo "(以上若为空 = thor 没有引入新警告)"