#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""正确解析/校验我们自己打的 v2 / v4 boot image（分版本读头部）"""
import struct
import sys

MAGIC = b"ANDROID!"


def check(path):
    with open(path, "rb") as f:
        hdr = f.read(4096)
        if hdr[:8] != MAGIC:
            print("%-40s BAD magic" % path)
            return
        hver = struct.unpack_from("<I", hdr, 40)[0]
        ok = True
        if hver in (0, 2):
            ksz, kaddr, rsz, raddr, ssz, saddr, tags, page = \
                struct.unpack_from("<IIIIIIII", hdr, 8)
            osver = struct.unpack_from("<I", hdr, 44)[0]
            name = hdr[48:64].split(b"\x00")[0].decode(errors="replace")
            cmd = hdr[64:576].split(b"\x00")[0].decode(errors="replace")
            extra = hdr[608:1632].split(b"\x00")[0].decode(errors="replace")
            print("%s" % path)
            print("  header v%d  page=%d  kernel=%d (0x%x)  ramdisk=%d (0x%x)"
                  "  tags=0x%x  osver=0x%x" %
                  (hver, page, ksz, kaddr, rsz, raddr, tags, osver))
            print("  name=%r cmdline=%r extra=%r" % (name, cmd, extra))
            # 逐段校验
            off = page
            f.seek(off)
            k = f.read(ksz)
            ok &= k[0x38:0x3c] == b"ARMd"          # arm64 Image magic @0x38
            off = ((off + ksz + page - 1) // page) * page
            f.seek(off)
            r = f.read(rsz)
            ok &= (rsz == 0) or (r[:2] == b"\x1f\x8b")   # gzip
            off = ((off + rsz + page - 1) // page) * page
            if ssz:
                off = ((off + ssz + page - 1) // page) * page
            f.seek(off)
            d = f.read(8)
            ok &= d[:4] == b"\xd0\x0d\xfe\xed"      # FDT magic
            print("  [分段校验] kernel ARMd=%s ramdisk gzip=%s dtb FDT=%s"
                  % (k[0x38:0x3c] == b"ARMd",
                     (rsz == 0) or r[:2] == b"\x1f\x8b",
                     d[:4] == b"\xd0\x0d\xfe\xed"))
        elif hver == 4:
            ksz, rsz, osver, hsize = struct.unpack_from("<IIII", hdr, 8)
            cmd = hdr[44:1580].split(b"\x00")[0].decode(errors="replace")
            print("%s" % path)
            print("  header v4  header_size=%d  kernel=%d  ramdisk=%d  osver=0x%x"
                  % (hsize, ksz, rsz, osver))
            print("  cmdline=%r" % cmd)
            f.seek(4096)
            k = f.read(ksz)
            ok &= k[0x38:0x3c] == b"ARMd"
            off = ((4096 + ksz + 4095) // 4096) * 4096
            f.seek(off)
            r = f.read(rsz)
            gz = (r[:2] == b"\x1f\x8b") if rsz else True
            print("  [分段校验] kernel ARMd=%s ramdisk gzip=%s"
                  % (k[0x38:0x3c] == b"ARMd", gz))
        else:
            print("%s  header v%d（未处理）" % (path, hver))
            return
        print("  => %s\n" % ("OK" if ok else "**有问题**"))


for p in sys.argv[1:]:
    check(p)