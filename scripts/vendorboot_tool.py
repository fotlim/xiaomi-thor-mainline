#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""解析 vendor_boot v4 头，并能用它重建一份（替换 dtb 段）"""
import struct
import sys

MAGIC = b"VNDRBOOT"


def parse(path):
    with open(path, "rb") as f:
        hdr = f.read(4096)
    assert hdr[:8] == MAGIC, "not a vendor_boot image"
    ver, page = struct.unpack_from("<II", hdr, 8)
    kaddr, raddr, vrsize = struct.unpack_from("<III", hdr, 16)
    cmdline = hdr[28:2076].split(b"\x00")[0].decode(errors="replace")
    tags = struct.unpack_from("<I", hdr, 2076)[0]
    name = hdr[2080:2096].split(b"\x00")[0].decode(errors="replace")
    hsize = struct.unpack_from("<I", hdr, 2096)[0]
    info = dict(ver=ver, page=page, kernel_addr=kaddr, ramdisk_addr=raddr,
                vendor_ramdisk_size=vrsize, cmdline=cmdline, tags_addr=tags,
                name=name, header_size=hsize)
    if ver >= 4:
        dsize = struct.unpack_from("<I", hdr, 2100)[0]
        daddr = struct.unpack_from("<Q", hdr, 2104)[0]
        info["dtb_size"] = dsize
        info["dtb_addr"] = daddr
    return info, hdr


def dump(path):
    info, _ = parse(path)
    for k, v in info.items():
        print("  %-20s %s" % (k, hex(v) if isinstance(v, int) and k != "page" else v))
    # 校验各段位置
    page = info["page"]
    with open(path, "rb") as f:
        f.seek(page)
        vr = f.read(16)
        print("  vendor_ramdisk 开头    %s" % vr.hex())
        off = page + ((info["vendor_ramdisk_size"] + page - 1) // page) * page
        f.seek(off)
        d = f.read(8)
        print("  dtb 段开头(@0x%x)     %s (FDT=%s)" %
              (off, d.hex(), d[:4] == b"\xd0\x0d\xfe\xed"))


if __name__ == "__main__":
    dump(sys.argv[1])