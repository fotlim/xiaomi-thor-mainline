#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""解析 Android vbmeta 镜像头部（AVB0），打印 flags / 算法 / 分区信息"""
import struct
import sys

AVB_MAGIC = b"AVB0"

# avb_vbmeta_image_header 的字段偏移（大端，和 AOSP avb_vbmeta_image.h 一致）
F = [
    ("magic", 0, 4, "4s"),
    ("required_libavb_version_major", 4, 4, "I"),
    ("required_libavb_version_minor", 8, 4, "I"),
    ("authentication_data_block_size", 12, 8, "Q"),
    ("auxiliary_data_block_size", 20, 8, "Q"),
    ("algorithm_type", 28, 4, "I"),
    ("hash_offset", 32, 8, "Q"),
    ("hash_size", 40, 8, "Q"),
    ("signature_offset", 48, 8, "Q"),
    ("signature_size", 56, 8, "Q"),
    ("public_key_offset", 64, 8, "Q"),
    ("public_key_size", 72, 8, "Q"),
    ("public_key_metadata_offset", 80, 8, "Q"),
    ("public_key_metadata_size", 88, 8, "Q"),
    ("descriptors_offset", 96, 8, "Q"),
    ("descriptors_size", 104, 8, "Q"),
    ("rollback_index", 112, 8, "Q"),
    ("flags", 120, 4, "I"),
    ("rollback_index_location", 124, 4, "I"),
    ("release_string", 128, 48, "48s"),
    ("reserved", 176, 80, "80s"),
]

ALGOS = {0: "NONE(未签名)", 1: "SHA256_RSA2048", 2: "SHA256_RSA4096",
         3: "SHA256_RSA8192", 4: "SHA512_RSA2048", 5: "SHA512_RSA4096",
         6: "SHA512_RSA8192"}


def parse(path):
    with open(path, "rb") as f:
        data = f.read(256)
    if data[:4] != AVB_MAGIC:
        print("%s: 不是 vbmeta 镜像（magic=%r）" % (path, data[:4]))
        return None
    hdr = {}
    for name, off, size, fmt in F:
        hdr[name] = struct.unpack_from(">" + fmt, data, off)[0]
    print("== %s" % path)
    print("  flags              : 0x%x  (%s)" % (
        hdr["flags"],
        "verification DISABLED" if hdr["flags"] & 2 else "verification ENABLED"))
    print("  flags(bit0)         : %s" % ("hash_tree DISABLED" if hdr["flags"] & 1 else "hash_tree enabled"))
    print("  algorithm           : %s" % ALGOS.get(hdr["algorithm_type"], hdr["algorithm_type"]))
    print("  rollback_index      : %d" % hdr["rollback_index"])
    print("  rollback_idx_loc    : %d" % hdr["rollback_index_location"])
    print("  release_string      : %r" % hdr["release_string"].split(b"\x00")[0].decode(errors="replace"))
    print("  descriptors_size    : %d bytes" % hdr["descriptors_size"])
    return hdr


if __name__ == "__main__":
    for p in sys.argv[1:]:
        parse(p)