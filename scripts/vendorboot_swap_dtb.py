#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""在原厂 vendor_boot 里"就地替换"DTB：保持 dtb_size/dtb_addr/ramdisk/footer 全部不变，
只把 DTB 区域的前半部分写成我们的 DT，其余补零（FDT 自带 totalsize，尾部零被忽略）。"""
import struct
import sys

src, dtb_path, out = sys.argv[1], sys.argv[2], sys.argv[3]
data = bytearray(open(src, "rb").read())
page = struct.unpack_from("<I", data, 12)[0]
vrsize = struct.unpack_from("<I", data, 24)[0]
dsize = struct.unpack_from("<I", data, 2100)[0]
daddr = struct.unpack_from("<Q", data, 2104)[0]

off = page + ((vrsize + page - 1) // page) * page
new_dtb = open(dtb_path, "rb").read()
assert new_dtb[:4] == b"\xd0\x0d\xfe\xed"
assert len(new_dtb) <= dsize, "DT 比原厂坑还大"

data[off:off + len(new_dtb)] = new_dtb
data[off + len(new_dtb):off + dsize] = b"\x00" * (dsize - len(new_dtb))

open(out, "wb").write(data)
print("DTB 区域 @0x%x，原厂 dsize=%d，写入 %d，补零 %d；dtb_addr=0x%x 不变"
      % (off, dsize, len(new_dtb), dsize - len(new_dtb), daddr))
print("总大小 %d（与原厂一致，AVB footer 保持原位）" % len(data))