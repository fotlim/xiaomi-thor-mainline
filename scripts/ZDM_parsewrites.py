#!/usr/bin/env python3
# ZDM: 从 vendor phy-msm-snps-eusb2.ko 的反汇编里抽出
#      所有 phy_write_mask(base, off, mask, val) 调用（按顺序）
import re, sys

DIS = '/mnt/f/thor/work/dts-mainline/out/phy-msm-snps-eusb2.dis'
FUNC = sys.argv[1] if len(sys.argv) > 1 else 'msm_eusb2_phy_init'

raw = open(DIS, encoding='utf-8', errors='replace').read().split('\n')

insns = []		# (addr, 指令文本) 或 None
for l in raw:
    l2 = l.lstrip()
    if not re.match(r'^[0-9a-f]+:', l2):
        insns.append(None)
        continue
    parts = l2.split('\t')
    addr = parts[0].rstrip(':')
    instr = ' '.join(p.strip() for p in parts[2:]) if len(parts) > 2 else ''
    insns.append((addr, instr))

start = None
for i, l in enumerate(raw):
    if ('<%s>:' % FUNC) in l:
        start = i
        break
if start is None:
    print('找不到函数', FUNC)
    sys.exit(1)

end = len(insns)
for i in range(start + 1, len(insns)):
    if re.match(r'^[0-9a-f]{16} <', raw[i]):
        end = i
        break

print('# %s  lines %d..%d' % (FUNC, start + 1, end))

val = {1: None, 2: None, 3: None}
base = False
out = []
others = []

def imm(txt):
    m = re.search(r'#(0x[0-9a-fA-F]+|\d+)', txt)
    if m:
        return int(m.group(1), 0)
    if 'wzr' in txt or 'xzr' in txt:
        return 0
    return None

for i in range(start, end):
    if not insns[i]:
        continue
    s = insns[i][1]
    if s.startswith('ldr') and '#360]' in s:
        base = True
        val = {1: None, 2: None, 3: None}
        continue
    m = re.match(r'movk\s+w([123]), #(0x[0-9a-fA-F]+|\d+), lsl #16', s)
    if m:
        r = int(m.group(1))
        val[r] = (val[r] or 0) | (int(m.group(2), 0) << 16)
        continue
    m = re.match(r'mov\s+w([123]), (.*)$', s)
    if m:
        r = int(m.group(1))
        v = imm(m.group(2))
        if v is not None:
            val[r] = v
        continue
    if s.startswith('bl'):
        tgt = s.split('<')[-1].rstrip('>') if '<' in s else '?'
        if base and None not in (val[1], val[2], val[3]):
            out.append((val[1], val[2], val[3]))
        else:
            others.append(tgt)
        base = False
        val = {1: None, 2: None, 3: None}
        continue

print('寄存器写调用数: %d' % len(out))
for off, mask, v in out:
    print('  off=0x%03x mask=0x%02x val=0x%02x' % (off, mask, v))
print('\n其它调用: %s' % (', '.join(others[:20])))