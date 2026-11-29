#!/usr/bin/env python3
# ZDC: 从 vendor 的 thor FDT 里抽出 PMIC ADC(vadc@3100) 的所有通道
import re

src = '/mnt/f/thor/work/dts-mainline/dt/device/thor-fdt.dts'
lines = open(src, encoding='utf-8', errors='replace').read().split('\n')

# 找 vadc@3100 节点范围
start = None
for i, l in enumerate(lines):
    if 'vadc@3100' in l:
        start = i
        break
if start is None:
    print('没找到 vadc@3100')
    raise SystemExit(1)

# 以缩进判断块结束：vadc 节点的缩进
indent = len(lines[start]) - len(lines[start].lstrip('\t'))
depth = 0
end = start
for i in range(start, len(lines)):
    l = lines[i]
    depth += l.count('{') - l.count('}')
    if depth == 0 and i > start:
        end = i
        break

print('vadc 节点: line %d..%d' % (start + 1, end + 1))

# 解析子节点
node = None
cur = {}
out = []
for l in lines[start + 1:end]:
    s = l.strip()
    m = re.match(r'^([a-z0-9_]+) \{$', s)
    if m and (len(l) - len(l.lstrip('\t'))) == indent + 1:
        if node:
            out.append(cur)
        node = m.group(1)
        cur = {'name': node}
        continue
    if node:
        if s.startswith('reg = <'):
            cur['reg'] = s
        elif s.startswith('label ='):
            cur['label'] = s
        elif s.startswith('qcom,pre-scaling'):
            cur['ps'] = s
        elif s.startswith('qcom,decimation'):
            cur['dec'] = s
        elif s.startswith('qcom,avg-samples'):
            cur['avg'] = s
        elif s.startswith('qcom,hw-settle-time'):
            cur['settle'] = s
        elif s.startswith('qcom,ratiometric'):
            cur['ratio'] = 'ratiometric'
        elif s.startswith('bias-pull'):
            cur['bias'] = s
if node:
    out.append(cur)

print('通道数: %d\n' % len(out))
for c in out:
    print('%-34s %-14s %-26s %-20s %-18s %s' % (
        c['name'], c.get('reg', ''), c.get('ps', ''),
        c.get('dec', ''), c.get('settle', ''), c.get('ratio', '') or c.get('bias', '')))