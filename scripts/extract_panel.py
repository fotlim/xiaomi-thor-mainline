#!/usr/bin/env python3
# extract_panel.py: 从 vendor-live-dt.dts 里把 thor 面板节点的整棵子树切出来，
# 单独存成一个小 dts，方便以后写主线 panel 驱动时查 timing / init 命令。
import re, os

SRC = '/mnt/f/thor/work/dts-mainline/out/vendor-live-dt.dts'
OUT = '/mnt/f/thor/work/dts-mainline/out/panel-l1_38_0c_0a.dts'
NAME = 'qcom,mdss_dsi_l1_38_0c_0a_dsc_cmd {'

lines = open(SRC, encoding='utf-8', errors='replace').read().split('\n')
start = None
for i, l in enumerate(lines):
    if NAME in l:
        start = i
        break
if start is None:
    raise SystemExit('没找到面板节点')

indent = len(lines[start]) - len(lines[start].lstrip('\t'))
end = None
for i in range(start + 1, len(lines)):
    s = lines[i]
    if s.strip() == '};' and (len(s) - len(s.lstrip('\t'))) == indent:
        end = i
        break
if end is None:
    raise SystemExit('没找到结尾')

body = lines[start:end + 1]

# 统计几个关键数组
def count_hex(text):
    return len(re.findall(r'\b[0-9a-f]{2}\b', text))

joined = '\n'.join(body)
stats = {}
for key in ['qcom,mdss-dsi-on-command', 'qcom,mdss-dsi-off-command',
            'qcom,mdss-dsi-timing-switch-command', 'qcom,mdss-dsi-panel-phy-timings']:
    stats[key] = (joined.count(key + ' ='), count_hex(joined))

hdr = ['/*',
       ' * Thor（Xiaomi 12S Ultra）面板节点 —— 从手机 live DT 原样抽出',
       ' *   %s  行 %d..%d' % (SRC, start + 1, end + 1),
       ' * 面板: "xiaomi 38 0c 0a cmd mode dsc dsi panel" (dsi_cmd_mode, 1440x3200, DSC)',
       ' * 用途: 写主线 panel 驱动时，timings / init 命令 / DSC 参数都从这里抄',
       ' */',
       '']
open(OUT, 'w', encoding='utf-8').write('\n'.join(hdr + body) + '\n')
print('写出 %s（%d 字节，%d 行）' % (OUT, os.path.getsize(OUT), len(body)))
print('\n=== 关键数组统计 ===')
for k, (n, b) in stats.items():
    print('  %-40s 出现 %d 次' % (k, n))
print('\n=== 子树里所有 timing@ 节点 ===')
for i in range(start, end):
    if 'timing@' in lines[i] and '{' in lines[i]:
        print('  %s' % lines[i].strip())
print('\n=== 子树里的属性名（去重，排除 mi,*）===')
names = sorted(set(re.findall(r'^\s*(qcom,[a-z0-9-]+) =', joined, re.M)))
for n in names:
    print('  ' + n)