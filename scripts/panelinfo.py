#!/usr/bin/env python3
# panelinfo.py: 从 thor board dtbo 里抽出 l1_38_0c_0a 面板节点的关键属性概览
import re

SRC = '/mnt/f/thor/work/dts-mainline/dt/thor_board_dtbo.dts'
NAME = 'qcom,mdss_dsi_l1_38_0c_0a_dsc_cmd'

lines = open(SRC, encoding='utf-8', errors='replace').read().split('\n')

start = None
for i, l in enumerate(lines):
    if NAME in l and '{' in l:
        start = i
        break
if start is None:
    print('没找到面板节点')
    raise SystemExit(1)

depth = 0
end = start
for i in range(start, len(lines)):
    depth += lines[i].count('{') - lines[i].count('}')
    if depth == 0 and i > start:
        end = i
        break

print('节点 %s  line %d..%d   (%d 行)' % (NAME, start + 1, end + 1, end - start))

# 想把一行里那种超长字节数组也截断显示
def short(v, n=110):
    v = v.strip()
    return v if len(v) <= n else v[:n] + ' ...(%d chars)' % len(v)

props = []
for i in range(start, end + 1):
    s = lines[i].strip()
    m = re.match(r'^(?:qcom,)?([a-z0-9,;-]+)\s*=\s*(.*)$', s)
    if m:
        props.append((i + 1, s))

print('\n属性/子节点数: %d\n' % len(props))
for ln, s in props:
    print('%-6d %s' % (ln, short(s)))

# 统计几个大数组的字节数
print('\n=== on-command / off-command 字节统计 ===')
for key in ['qcom,mdss-dsi-on-command', 'qcom,mdss-dsi-off-command',
            'qcom,mdss-dsi-post-init', 'qcom,mdss-dsi-timing-switch-command',
            'qcom,mdss-dsi-panel-status-command']:
    total = 0
    segs = 0
    for i in range(start, end + 1):
        s = lines[i].strip()
        if s.startswith(key + ' ='):
            body = s
            j = i
            while body.count('[') > body.count(']') and j + 1 < end:
                j += 1
                body += ' ' + lines[j].strip()
            hexbytes = re.findall(r'\b[0-9a-f]{2}\b', body)
            total += len(hexbytes)
            segs += 1
    if segs:
        print('%-40s %d 段, 共 %d 字节' % (key, segs, total))