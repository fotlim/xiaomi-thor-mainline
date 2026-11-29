#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""给官方包那份 DT 的 /memory 节点填上真实内存图（原厂包里是 <0 0 0 0> 占位符，等 ABL 填）。
   顺便把 /chosen 也改好（bootargs + initrd 指针）。"""
import re
import sys

src_path, out_path = sys.argv[1], sys.argv[2]
initrd_hi, initrd_lo, end_hi, end_lo = sys.argv[3:7]
bootargs = sys.argv[7]

src = open(src_path, encoding="utf-8", errors="replace").read()

# ---- 1) /memory 的真实图（来自本机 ABL 注入后的值，与 thor-local.dts 一致）----
MEM_REG = ("<0x00 0x80000000 0x00 0x6a000000>,\n"
           "\t\t      <0x00 0xf4600000 0x00 0xba00000>,\n"
           "\t\t      <0x08 0x00000000 0x00 0x37500000>,\n"
           "\t\t      <0x09 0x00000000 0x01 0x80000000>,\n"
           "\t\t      <0x08 0x40000000 0x00 0xc000000>,\n"
           "\t\t      <0x08 0x37b00000 0x00 0x1e00000>")

m = re.search(r"^\tmemory \{\n(.*?\n)\t\};", src, re.S | re.M)
if not m:
    m = re.search(r"^\tmemory@[0-9a-f]+ \{\n(.*?\n)\t\};", src, re.S | re.M)
assert m, "找不到 /memory 节点"
block = m.group(0)
newblock = re.sub(r"reg = <[^;]*>;", "reg = " + MEM_REG + ";", block, count=1)
src = src.replace(block, newblock, 1)
print("已填 /memory 图（6 段）")

# ---- 2) /chosen ----
cm = re.search(r"^\tchosen \{", src, re.M)
assert cm, "找不到 /chosen"
i = src.index("{", cm.start())
depth = 0
end = None
for j in range(i, len(src)):
    if src[j] == "{":
        depth += 1
    elif src[j] == "}":
        depth -= 1
        if depth == 0:
            end = j
            break
assert end
cb = src[cm.start():end + 1]
cb = re.sub(r"^\s*linux,initrd-(start|end) = <[^>]*>;\s*\n", "", cb, flags=re.M)
if re.search(r'^\s*bootargs = ".*";\s*$', cb, re.M):
    cb = re.sub(r'^\s*bootargs = ".*";\s*$', '\t\tbootargs = "%s";' % bootargs, cb, count=1, flags=re.M)
else:
    cb = cb.replace("{", '{\n\t\tbootargs = "%s";' % bootargs, 1)
cb = cb.rstrip()
assert cb.endswith("};")
cb = cb[:-2] + ('\t\tlinux,initrd-start = <0x%s 0x%s>;\n'
                '\t\tlinux,initrd-end = <0x%s 0x%s>;\n'
                '\t};' % (initrd_hi, initrd_lo, end_hi, end_lo))
src = src[:cm.start()] + cb + src[end + 1:]
print("已改 /chosen")

open(out_path, "w", encoding="utf-8").write(src)
print("写出", out_path)