#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""把 vendor_boot 镜像补零到整分区大小，抹掉尾部的旧 AVB footer，再刷。"""
import sys

PART_SIZE = 0x6000000      # 96 MiB，fastboot getvar partition-size:vendor_boot

src, out = sys.argv[1], sys.argv[2]
data = open(src, "rb").read()
assert len(data) <= PART_SIZE, "镜像比分区还大"
with open(out, "wb") as f:
    f.write(data)
    f.write(b"\x00" * (PART_SIZE - len(data)))
print("padded %d -> %d bytes (partition size), 尾部 %d B 清零" %
      (len(data), PART_SIZE, PART_SIZE - len(data)))