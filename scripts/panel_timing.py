#!/usr/bin/env python3
# panel_timing.py: 从 out/panel-l1_38_0c_0a.dts 里把每个 timing 的非命令属性列出来，
# 并把 60Hz 档的 on-command / off-command 展开成字节列表（便于抄进 C 数组）。
import re, sys

SRC = '/mnt/f/thor/work/dts-mainline/out/panel-l1_38_0c_0a.dts'
lines = open(SRC, encoding='utf-8', errors='replace').read().split('\n')

# 找 timing@ 节点范围
nodes = []
for i, l in enumerate(lines):
    m = re.match(r'^\s*(timing@[a-z0-9_]+) \{', l)
    if m:
        indent = len(l) - len(l.lstrip('\t'))
        j = i + 1
        while j < len(lines):
            s = lines[j]
            if s.strip() == '};' and (len(s) - len(s.lstrip('\t'))) == indent:
                break
            j += 1
        nodes.append((m.group(1), i, j))

print('timing 节点: %s' % ', '.join(n[0] for n in nodes))
print()

WANT = ['qcom,mdss-dsi-panel-width', 'qcom,mdss-dsi-panel-height', 'qcom,mdss-dsi-h-front-porch',
        'qcom,mdss-dsi-h-back-porch', 'qcom,mdss-dsi-h-pulse-width', 'qcom,mdss-dsi-h-sync-skew',
        'qcom,mdss-dsi-v-back-porch', 'qcom,mdss-dsi-v-front-porch', 'qcom,mdss-dsi-v-pulse-width',
        'qcom,mdss-dsi-h-sync-pulse', 'qcom,mdss-dsi-h-left-border', 'qcom,mdss-dsi-h-right-border',
        'qcom,mdss-dsi-v-top-border', 'qcom,mdss-dsi-v-bottom-border',
        'qcom,mdss-dsi-panel-framerate', 'qcom,mdss-dsi-panel-clockrate',
        'qcom,mdss-dsi-panel-phy-timings', 'qcom,mdss-dsi-underflow-color',
        'qcom,mdss-dsi-t-clk-post', 'qcom,mdss-dsi-t-clk-pre',
        'qcom,mdss-dsi-panel-jitter', 'qcom,mdss-dsi-panel-on-frame', 'qcom,mdss-dsi-traffic-mode']

for name, a, b in nodes:
    print('=== %s ===' % name)
    for i in range(a, b):
        s = lines[i].strip()
        for w in WANT:
            if s.startswith(w + ' ='):
                print('  ' + s[:160])
    print()

# 把 60Hz 的 on-command 展开
target = 'timing@wqhd_60hz_index_00'
for name, a, b in nodes:
    if name != target:
        continue
    for key in ['qcom,mdss-dsi-on-command', 'qcom,mdss-dsi-off-command']:
        txt = ''
        i = a
        while i < b:
            s = lines[i].strip()
            if s.startswith(key + ' ='):
                txt = s
                while txt.count('[') > txt.count(']') and i + 1 < b:
                    i += 1
                    txt += ' ' + lines[i].strip()
                break
            i += 1
        if not txt:
            continue
        # 只取 [] 里的字节（hex 形式）或 <> 里的 32bit
        body = txt.split('=', 1)[1]
        hexbytes = re.findall(r'\b[0-9a-f]{2}\b', body)
        words = re.findall(r'0x[0-9a-f]+', body)
        print('%s: %d 字节 / %d 个 32 位字' % (key, len(hexbytes), len(words)))
        if hexbytes:
            print('  前 64 字节: ' + ' '.join(hexbytes[:64]))
        if words:
            print('  前 32 字: ' + ' '.join(words[:32]))