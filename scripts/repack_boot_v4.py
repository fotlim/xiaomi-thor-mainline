#!/usr/bin/env python3
"""Repack an existing v4 boot image with the stock header parameters.

Our delivery image is produced with header_version=4/os_version=0, which is fine
for `fastboot boot` but not for a cold boot from a slot: ABL checks os_version /
header_size against the stock image. This rewrites only the header and keeps the
exact kernel (stage0 loader blob) and ramdisk bytes.
"""
import argparse
import struct
import sys

MAGIC = b"ANDROID!"
V4 = 1580


def pad(data, page):
    rem = len(data) % page
    return data + b"\x00" * (page - rem) if rem else data


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--in", dest="src", required=True)
    ap.add_argument("--out", dest="dst", required=True)
    ap.add_argument("--os-version", type=lambda x: int(x, 0), required=True)
    ap.add_argument("--header-size", type=int, default=1584)
    ap.add_argument("--cmdline", default="console=tty0")
    ap.add_argument("--page-size", type=int, default=4096)
    a = ap.parse_args()

    d = open(a.src, "rb").read()
    assert d[:8] == MAGIC, "不是 Android boot image"
    ks, rs = struct.unpack("<2I", d[8:16])
    ver = struct.unpack("<I", d[40:44])[0]
    assert ver == 4, f"只支持 v4，实际 {ver}"
    page = a.page_size
    kernel = d[page:page + ks]
    ramdisk_off = page + ((ks + page - 1) // page) * page
    ramdisk = d[ramdisk_off:ramdisk_off + rs]
    assert len(kernel) == ks and len(ramdisk) == rs

    hdr = bytearray(a.header_size)
    struct.pack_into("<8s", hdr, 0, MAGIC)
    struct.pack_into("<I", hdr, 8, ks)
    struct.pack_into("<I", hdr, 12, rs)
    struct.pack_into("<I", hdr, 16, a.os_version)
    struct.pack_into("<I", hdr, 20, a.header_size)
    struct.pack_into("<I", hdr, 40, 4)
    struct.pack_into("<1536s", hdr, 44, a.cmdline.encode()[:1535])
    out = pad(bytes(hdr), page) + pad(kernel, page) + pad(ramdisk, page)
    open(a.dst, "wb").write(out)
    print(f"wrote {a.dst} ({len(out)} bytes) os_version={a.os_version:#x} "
          f"header_size={a.header_size} kernel={ks} ramdisk={rs}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
