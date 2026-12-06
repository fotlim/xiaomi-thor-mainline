#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""最小 Android boot image 打包器（支持 header v2 / v4），只依赖标准库。
v2: header(1632B) + kernel + ramdisk + second + dtb，各段按 page_size 对齐
v4: header(1580B) + kernel + ramdisk，按 4096 对齐（dtb 不在 boot.img 里）
"""
import argparse
import hashlib
import struct
import sys

MAGIC = b"ANDROID!"
BOOT_NAME_SIZE = 16
BOOT_ARGS_SIZE = 512
BOOT_EXTRA_ARGS_SIZE = 1024
V2_HDR_SIZE = 1632
V4_HDR_SIZE = 1580


def pad(data, page):
    rem = len(data) % page
    return data + b"\x00" * (page - rem) if rem else data


def sha1_id(kernel, ramdisk, second, page):
    h = hashlib.sha1()
    h.update(struct.pack("<I", len(kernel)))
    h.update(kernel)
    h.update(struct.pack("<I", len(ramdisk)))
    h.update(ramdisk)
    h.update(struct.pack("<I", len(second)))
    h.update(second)
    return h.digest()


def build_v2(kernel, ramdisk, second, dtb, cmdline, page, kernel_addr,
             ramdisk_addr, tags_addr, os_version, name):
    cmd = cmdline.encode()
    assert len(cmd) <= BOOT_ARGS_SIZE, "cmdline 太长"
    hdr = bytearray(V2_HDR_SIZE)
    struct.pack_into("<8s", hdr, 0, MAGIC)
    struct.pack_into("<I", hdr, 8, len(kernel))          # kernel_size
    struct.pack_into("<I", hdr, 12, kernel_addr)         # kernel_addr
    struct.pack_into("<I", hdr, 16, len(ramdisk))        # ramdisk_size
    struct.pack_into("<I", hdr, 20, ramdisk_addr)        # ramdisk_addr
    struct.pack_into("<I", hdr, 24, len(second))         # second_size
    struct.pack_into("<I", hdr, 28, 0)                   # second_addr
    struct.pack_into("<I", hdr, 32, tags_addr)           # tags_addr
    struct.pack_into("<I", hdr, 36, page)                # page_size
    struct.pack_into("<I", hdr, 40, 2)                   # header_version = 2
    struct.pack_into("<I", hdr, 44, os_version)          # os_version
    struct.pack_into("<16s", hdr, 48, name.encode()[:15])  # name
    struct.pack_into("<512s", hdr, 64, cmd)              # cmdline
    struct.pack_into("<32s", hdr, 576,
                     sha1_id(kernel, ramdisk, second, page))  # id
    out = pad(bytes(hdr), page) + pad(kernel, page) + pad(ramdisk, page)
    if second:
        out += pad(second, page)
    if dtb:
        out += pad(dtb, page)
    return out


def build_v4(kernel, ramdisk, cmdline, page, os_version, header_size=V4_HDR_SIZE):
    cmd = cmdline.encode()
    assert len(cmd) <= 1536, "cmdline 太长"
    assert header_size >= V4_HDR_SIZE
    hdr = bytearray(header_size)
    struct.pack_into("<8s", hdr, 0, MAGIC)
    struct.pack_into("<I", hdr, 8, len(kernel))
    struct.pack_into("<I", hdr, 12, len(ramdisk))
    struct.pack_into("<I", hdr, 16, os_version)
    struct.pack_into("<I", hdr, 20, header_size)         # header_size
    struct.pack_into("<I", hdr, 40, 4)                   # header_version
    struct.pack_into("<1536s", hdr, 44, cmd)
    # 1580..: AVB signature_size（无签名写 0）；原厂 boot.img 的 header_size 是 1584
    return pad(bytes(hdr), page) + pad(kernel, page) + pad(ramdisk, page)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--kernel", required=True)
    ap.add_argument("--ramdisk", default=None)
    ap.add_argument("--second", default=None)
    ap.add_argument("--dtb", default=None)
    ap.add_argument("--cmdline", default="console=tty0")
    ap.add_argument("--header-version", type=int, default=2, choices=(2, 4))
    ap.add_argument("--page-size", type=int, default=4096)
    ap.add_argument("--kernel-addr", type=lambda x: int(x, 0), default=0x00008000)
    ap.add_argument("--ramdisk-addr", type=lambda x: int(x, 0), default=0x01000000)
    ap.add_argument("--tags-addr", type=lambda x: int(x, 0), default=0x00000100)
    ap.add_argument("--os-version", type=lambda x: int(x, 0), default=0)
    ap.add_argument("--header-size", type=int, default=V4_HDR_SIZE)
    ap.add_argument("--name", default="thor-mainline")
    ap.add_argument("--output", required=True)
    a = ap.parse_args()

    rd = open(a.kernel, "rb").read()
    ram = open(a.ramdisk, "rb").read() if a.ramdisk else b""
    sec = open(a.second, "rb").read() if a.second else b""
    dtb = open(a.dtb, "rb").read() if a.dtb else b""

    if a.header_version == 2:
        img = build_v2(rd, ram, sec, dtb, a.cmdline, a.page_size, a.kernel_addr,
                       a.ramdisk_addr, a.tags_addr, a.os_version, a.name)
    else:
        img = build_v4(rd, ram, a.cmdline, a.page_size, a.os_version, a.header_size)

    with open(a.output, "wb") as f:
        f.write(img)
    print("wrote %s  (%d bytes, v%d, kernel=%d ramdisk=%d dtb=%d)" %
          (a.output, len(img), a.header_version, len(rd), len(ram), len(dtb)))
    return 0


if __name__ == "__main__":
    sys.exit(main())