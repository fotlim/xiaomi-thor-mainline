#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""A/B 实验用：只改 vendor_boot 里一个字节（ramdisk 内部），DT 与 AVB footer 全保留"""
import struct
import sys

src, out = sys.argv[1], sys.argv[2]
data = bytearray(open(src, "rb").read())
page = struct.unpack_from("<I", data, 12)[0]
vrsize = struct.unpack_from("<I", data, 24)[0]
off = page + 1000                      # ramdisk 中间某个字节
old = data[off]
data[off] = old ^ 0x01
open(out, "wb").write(data)
print("flipped byte @0x%x: 0x%02x -> 0x%02x  (page=%d, ramdisk=%d, 全套 footer 保留)"
      % (off, old, data[off], page, vrsize))