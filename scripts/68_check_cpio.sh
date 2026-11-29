#!/bin/bash
# 用系统 cpio 校验我们自己打的 initramfs archive
set -o pipefail
for d in glibctest bigtest barekexec3 barekexec exectest; do
  f=/home/builder/thor-mainline/$d/ir.cpio
  echo "===== $d ($(stat -c%s "$f" 2>/dev/null) bytes) ====="
  if [ ! -f "$f" ]; then echo "  (没有这个文件)"; continue; fi
  cpio -itv < "$f" 2>&1 | head -12
  echo "  --- 校验结果 ---"
  cpio -i --only-verify-crc --to-stdout < "$f" > /dev/null 2>&1 && echo "  CRC/结构 OK" || echo "  cpio 报错（见上）"
done