#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""用原厂 vendor_boot 的 ramdisk + 我们的 dtb，重建一份 vendor_boot v4。
其余字段（cmdline / addr / page / header_size）全部照抄原厂，只换 DT。"""
import struct
import sys

MAGIC = b"VNDRBOOT"


def pad(data, page):
    rem = len(data) % page
    return data + b"\x00" * (page - rem) if rem else data


def main():
    src, dtb_path, out = sys.argv[1], sys.argv[2], sys.argv[3]

    with open(src, "rb") as f:
        hdr = bytearray(f.read(2128))
        assert bytes(hdr[:8]) == MAGIC
        ver, page = struct.unpack_from("<II", hdr, 8)
        assert ver == 4, "只处理 v4"
        vrsize = struct.unpack_from("<I", hdr, 24)[0]
        f.seek(page)
        vramdisk = f.read(vrsize)
        dtb_off = page + ((vrsize + page - 1) // page) * page
        f.seek(dtb_off)
        old_dtb = f.read(struct.unpack_from("<I", hdr, 2100)[0])

    new_dtb = open(dtb_path, "rb").read()
    assert new_dtb[:4] == b"\xd0\x0d\xfe\xed", "不是 FDT"

    # 改 dtb_size（dtb_addr 保持原厂的 0x1f00000 不动）
    struct.pack_into("<I", hdr, 2100, len(new_dtb))

    img = pad(bytes(hdr), page) + pad(vramdisk, page) + pad(new_dtb, page)
    with open(out, "wb") as f:
        f.write(img)

    print("stock : vendor_ramdisk=%d  dtb=%d  cmdline=%r" %
          (vrsize, len(old_dtb),
           hdr[28:2076].split(b"\x00")[0].decode(errors="replace")))
    print("new   : vendor_ramdisk=%d  dtb=%d  dtb_addr=0x%x  total=%d" %
          (vrsize, len(new_dtb), struct.unpack_from("<Q", hdr, 2104)[0], len(img)))
    print("pad   : 原厂分区 100663296 B，新镜像 %d B（短了 %d B，ABL 按头部长度读，没问题）" %
          (len(img), 100663296 - len(img)))


if __name__ == "__main__":
    main()