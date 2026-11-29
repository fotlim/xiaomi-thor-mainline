# -*- coding: utf-8 -*-
"""决定性实验：把原厂 vendor_boot 里的 DTB 改一个 ASCII 字符，其余一切不变。
   - 若 ABL 仍能引导  => DTB 没有哈希校验，问题在"我们的 DT 内容"
   - 若 ABL 拒绝引导  => DTB 被哈希/签名校验，换 DT 这条路彻底不通
"""
import struct
import sys

SRC = "/mnt/f/thor/work/dts-mainline/backup/vendor_boot_a.img"
OUT = "/mnt/f/thor/work/dts-mainline/out/boot/vendor_boot-dtbonechar.img"

data = bytearray(open(SRC, "rb").read())
page = struct.unpack_from("<I", data, 12)[0]
vrsize = struct.unpack_from("<I", data, 24)[0]
dsize = struct.unpack_from("<I", data, 2100)[0]
doff = page + ((vrsize + page - 1) // page) * page

needle = b"Qualcomm Technologies"
rel = data.find(needle, doff, doff + dsize)
if rel < 0:
    print("没找到 model 字符串，放弃")
    sys.exit(1)

old = data[rel]
data[rel] = ord("T") if old == ord("t") else ord("t")

open(OUT, "wb").write(data)
print("DTB 区域 @0x%x, dsize=%d" % (doff, dsize))
print("改了 1 个字节 @0x%x: '%s' -> '%s'" % (rel, chr(old), chr(data[rel])))
print("输出: %s (%d 字节，与原厂完全同尺寸)" % (OUT, len(data)))