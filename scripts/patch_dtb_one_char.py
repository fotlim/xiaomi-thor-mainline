#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""把原厂 DTB 里的一个 ASCII 字符改掉（不动结构/长度/偏移），用来判断 ABL 是否对 DTB 做哈希校验"""
import sys

src_dtb = open(sys.argv[1], "rb").read()
needle = b"thor based on"
i = src_dtb.find(needle)
if i < 0:
    print("找不到 model 字符串")
    sys.exit(1)
patched = bytearray(src_dtb)
old = patched[i]
patched[i] = ord("T") if old == ord("t") else ord("t")
open(sys.argv[2], "wb").write(patched)
print("DTB @0x%x: '%s' -> '%s'（只改一个字节，长度/偏移全不变）"
      % (i, chr(old), chr(patched[i])))