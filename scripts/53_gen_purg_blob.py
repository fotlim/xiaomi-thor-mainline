#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""把重链接后的 purgatory 变成 C 头文件（字节数组 + 三个符号偏移）"""
import re
import subprocess
import sys

BASE = 0xA604000000
ELF = "/home/builder/thor-mainline/purg/purg.elf"
BIN = "/home/builder/thor-mainline/purg/purg.bin"
OUT = "/mnt/f/thor/work/dts-mainline/scripts/purg_blob.h"

# 取符号
out = subprocess.check_output(
    ["aarch64-linux-gnu-readelf", "-sW", ELF], text=True)
syms = {}
for line in out.splitlines():
    m = re.match(r"\s*\d+:\s+([0-9a-f]+)\s+(\d+)\s+(\w+)\s+\w+\s+\w+\s+\d+\s+(\S+)$", line)
    if m:
        syms[m.group(4)] = int(m.group(1), 16)

need = ["purgatory_start", "arm64_kernel_entry", "arm64_dtb_addr"]
for n in need:
    if n not in syms:
        print("缺符号:", n)
        sys.exit(1)

data = open(BIN, "rb").read()
offs = {n: syms[n] - BASE for n in need}
for n, v in offs.items():
    if v < 0 or v >= len(data):
        print("符号 %s 偏移 0x%x 超出 blob(%d)" % (n, v, len(data)))
        sys.exit(1)

lines = []
lines.append("/* 自动生成：purgatory blob（已重链接到 0x%x）*/" % BASE)
lines.append("#define PURG_BASE 0x%xUL" % BASE)
lines.append("#define PURG_SIZE %d" % len(data))
lines.append("#define PURG_START_OFF 0x%x" % offs["purgatory_start"])
lines.append("#define PURG_ENTRY_OFF 0x%x" % offs["arm64_kernel_entry"])
lines.append("#define PURG_DTB_OFF 0x%x" % offs["arm64_dtb_addr"])
lines.append("static const unsigned char purg_blob[] = {")
for i in range(0, len(data), 12):
    chunk = data[i:i+12]
    lines.append("    " + ",".join("0x%02x" % b for b in chunk) + ",")
lines.append("};")
open(OUT, "w").write("\n".join(lines) + "\n")

print("生成 %s" % OUT)
print("  blob %d 字节, 符号偏移: start=0x%x entry=0x%x dtb=0x%x" %
      (len(data), offs["purgatory_start"], offs["arm64_kernel_entry"],
       offs["arm64_dtb_addr"]))