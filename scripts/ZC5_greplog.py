#!/usr/bin/env python3
# ZC5: 在 klog2.txt 里找 i2c/geniqup/clk 相关上下文
import sys, re

lines = open('/mnt/f/thor/work/dts-mainline/out/klog2.txt', encoding='utf-8').read().split('\n')

def show(pat, ctx=0, limit=40):
    print('\n===== /%s/ =====' % pat)
    rx = re.compile(pat, re.I)
    n = 0
    for i, l in enumerate(lines):
        if rx.search(l):
            print(l)
            n += 1
            if n >= limit:
                print('... (截断)')
                break

for p in ['geniqup', '9c0000', '994000', 'qupv3', 'geni']:
    show(p)
print('\n===== 时钟/gcc =====')
show(r'clk|clock', limit=25)
print('\n===== rpmh / smmu =====')
show(r'rpmh|smmu', limit=25)
print('\n===== 0.3~0.6 s 全部（设备探测密集区）=====')
for l in lines:
    m = re.match(r'\[\s*([0-9.]+)\]', l)
    if m and 0.30 <= float(m.group(1)) <= 0.55:
        print(l)