#!/bin/bash
# 把 kexec-tools 里 arm64 相关的关键源码/产物拷到工作区，方便逐行读
set -o pipefail
SRC=/home/builder/thor-mainline/kexec/kexec-tools-2.0.29
DST=/mnt/f/thor/work/dts-mainline/out/kexec-src
mkdir -p "$DST"
cp -f "$SRC/kexec/arch/arm64/kexec-arm64.c"        "$DST/" 2>/dev/null
cp -f "$SRC/kexec/arch/arm64/kexec-arm64.h"        "$DST/" 2>/dev/null
cp -f "$SRC/kexec/arch/arm64/kexec-image-arm64.c"  "$DST/" 2>/dev/null
cp -f "$SRC/purgatory/arch/arm64/purgatory-arm64.c" "$DST/" 2>/dev/null
cp -f "$SRC/purgatory/arch/arm64/entry.S"          "$DST/" 2>/dev/null
cp -f "$SRC/purgatory/arch/arm64/include/purgatory-arch.h" "$DST/" 2>/dev/null
cp -f "$SRC/purgatory/purgatory.ro"                "$DST/" 2>/dev/null
cp -f "$SRC/kexec/purgatory.c"                     "$DST/purgatory-array.c" 2>/dev/null
ls -la "$DST"
echo
echo "=== 各文件行数 ==="
wc -l "$DST"/*.c "$DST"/*.S "$DST"/*.h 2>/dev/null