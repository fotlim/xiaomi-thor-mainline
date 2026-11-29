#!/usr/bin/env python3
"""核对 dtb 头部字段和文件长度是否自洽（内核的 fdt_check_header 会挑这些）。"""
import struct
import sys


def check(path):
    data = open(path, 'rb').read()
    magic, totalsize, off_s, off_str, off_mem, ver, last_ver, boot_cpu, size_str, size_s = \
        struct.unpack('>10I', data[:40])
    print(f"--- {path}")
    print(f"  file          = {len(data)}")
    print(f"  magic         = 0x{magic:08x} ({'OK' if magic == 0xd00dfeed else 'BAD'})")
    print(f"  totalsize     = {totalsize}  {'OK' if totalsize == len(data) else 'MISMATCH vs file!'}")
    print(f"  off_dt_struct = 0x{off_s:x}  size_dt_struct = 0x{size_s:x}")
    print(f"  off_dt_strings= 0x{off_str:x}  size_dt_strings= 0x{size_str:x}")
    print(f"  off_mem_rsv   = 0x{off_mem:x}")
    print(f"  version       = {ver}  last_comp = {last_ver}  boot_cpuid = {boot_cpu}")
    ok = True
    if totalsize != len(data):
        ok = False
    if off_s + size_s > totalsize:
        print("  !! struct 段越界")
        ok = False
    if off_str + size_str > totalsize:
        print("  !! strings 段越界")
        ok = False
    if off_s % 4:
        print("  !! struct 未 4 字节对齐")
        ok = False
    print("  =>", "SELF-CONSISTENT" if ok else "BROKEN")
    return ok


for p in sys.argv[1:]:
    check(p)