import re, sys

p = "/mnt/f/thor/work/dts-mainline/dt/merged_vb_01.dts"
txt = open(p, encoding="utf-8", errors="replace").read()

# 粗扫所有 reg = <hi lo size_hi size_lo ...> 四元组（64位地址/长度）
pat = re.compile(r"reg\s*=\s*<([^>]*)>")
regions = []
for m in pat.finditer(txt):
    toks = m.group(1).split()
    if len(toks) < 4:
        continue
    try:
        words = [int(t, 0) for t in toks]
    except ValueError:
        continue
    if len(words) % 4:
        continue
    for i in range(0, len(words), 4):
        base = (words[i] << 32) | words[i+1]
        size = (words[i+2] << 32) | words[i+3]
        if size:
            regions.append((base, size))

TARGETS = [(0xC0000000, 0x4000000), (0xD0000000, 0x3000000), (0xD4000000, 0x2000000),
           (0xb8000000, 0x02b00000)]
print("=== 与候选地址重叠的 reg 区间（来自原厂合并 DT）===")
hit = 0
for base, size in regions:
    for tb, ts in TARGETS:
        if base < tb + ts and tb < base + size:
            print(f"  重叠: 0x{base:x}+0x{size:x}  vs 候选 0x{tb:x}+0x{ts:x}")
            hit += 1
print("  无重叠" if hit == 0 else f"  共 {hit} 处重叠")

print()
print("=== 高端 reserved-memory 节点名与区间（>=0xC0000000）===")
# 找 reserved-memory 下每个子节点的 reg
sec = re.search(r"reserved-memory\s*\{(.*?)\n\t\};", txt, re.S)
if sec:
    body = sec.group(1)
    for nm in re.finditer(r"([A-Za-z0-9_@\-]+)\s*\{([^{}]*)\}", body):
        name, inner = nm.group(1), nm.group(2)
        rm = re.search(r"reg\s*=\s*<([^>]*)>", inner)
        if not rm:
            continue
        toks = rm.group(1).split()
        if len(toks) < 4:
            continue
        try:
            w = [int(t, 0) for t in toks]
        except ValueError:
            continue
        base = (w[0] << 32) | w[1]
        size = (w[2] << 32) | w[3]
        if base >= 0xB0000000:
            print(f"  {name:32s} 0x{base:010x} + 0x{size:x}")
else:
    print("  (未找到 reserved-memory 段)")