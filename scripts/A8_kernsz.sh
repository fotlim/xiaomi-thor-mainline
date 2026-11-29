#!/bin/bash
cd /mnt/f/thor/work/dts-mainline || exit 1
for f in out/boot/thor-boot-bigtest.img out/boot/thor-boot-exectest.img out/boot/thor-boot-v4.img out/boot/thor-boot-barekexec3.img; do
  echo "== $f"
  if [ -f "$f" ]; then
    python3 scripts/verify_bootimg.py "$f" 2>&1 | head -4
  else
    echo "  (不存在)"
  fi
done