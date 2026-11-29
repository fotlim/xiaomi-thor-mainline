#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""把厂商 DT 反编译文本里的 /chosen 改成我们需要的 bootargs + initrd 指针"""
import re
import sys

src = open(sys.argv[1], encoding="utf-8", errors="replace").read()
initrd_hi, initrd_lo, end_hi, end_lo = sys.argv[2:6]
bootargs = sys.argv[6]

# 找 chosen { ... }（顶层）
m = re.search(r"^\tchosen \{", src, re.M)
if not m:
    sys.exit("找不到 chosen 节点")
start = m.start()
# 从 start 开始数花括号
i = src.index("{", start)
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
assert end, "chosen 花括号不配对"

block = src[start:end + 1]
# 去掉旧的 initrd 指针
block = re.sub(r"^\s*linux,initrd-(start|end) = <[^>]*>;\s*\n", "", block, flags=re.M)
# 替换 bootargs
if re.search(r"^\s*bootargs = \".*\";\s*$", block, re.M):
    block = re.sub(r"^\s*bootargs = \".*\";\s*$",
                   '\t\tbootargs = "%s";' % bootargs, block, count=1, flags=re.M)
else:
    block = block.replace("{", '{\n\t\tbootargs = "%s";' % bootargs, 1)
# 插入新的 initrd 指针
block = block.replace("};", '\t\tlinux,initrd-start = <0x%s 0x%s>;\n\t\tlinux,initrd-end = <0x%s 0x%s>;\n\t};'
                      % (initrd_hi, initrd_lo, end_hi, end_lo), 1) if block.rstrip().endswith("};") else block

out = src[:start] + block + src[end + 1:]
open(sys.argv[7], "w", encoding="utf-8").write(out)
print("已改 /chosen：bootargs=%r, initrd=0x%s%s..0x%s%s" % (bootargs, initrd_hi, initrd_lo, end_hi, end_lo))