#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""把目录打成 cpio newc（initramfs 格式），只依赖标准库。"""
import os
import stat
import sys


def newc_entry(name, data, mode, ino):
    namez = name.encode() + b"\x00"
    hdr = b"070701"
    fields = [
        ino, mode, 0, 0, 1, 0, len(data), 0, 0, 0, 0, len(namez), 0,
    ]
    hdr += b"".join(b"%08X" % f for f in fields)
    body = hdr + namez
    body += b"\x00" * ((4 - len(body) % 4) % 4)
    body += data
    body += b"\x00" * ((4 - len(data) % 4) % 4)
    return body


def main():
    src = sys.argv[1]
    out = sys.argv[2]
    ino = 1
    blob = bytearray()
    for root, dirs, files in os.walk(src):
        dirs.sort()
        rel_root = os.path.relpath(root, src)
        if rel_root != ".":
            name = rel_root + "/"
            blob += newc_entry(name, b"", stat.S_IFDIR | 0o755, ino)
            ino += 1
        for fn in sorted(files):
            p = os.path.join(root, fn)
            rel = os.path.relpath(p, src)
            st = os.stat(p)
            mode = stat.S_IFREG | (st.st_mode & 0o777)
            with open(p, "rb") as f:
                data = f.read()
            blob += newc_entry(rel, data, mode, ino)
            ino += 1
    # trailer
    blob += newc_entry("TRAILER!!!", b"", 0, 0)
    with open(out, "wb") as f:
        f.write(blob)
    print("wrote %s (%d bytes)" % (out, len(blob)))


if __name__ == "__main__":
    main()