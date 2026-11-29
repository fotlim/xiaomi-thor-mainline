#!/usr/bin/env python3
# ZC4: 从 klog2.raw 里把内核日志抽成文本（跳过 256 字节头），并做几个关键检索
import re, sys

raw = open('/mnt/f/thor/work/dts-mainline/out/klog2.raw', 'rb').read()
# 头部 256 字节是我们的 "# p130 bytes=..." 头
body = raw[256:]
# printk 记录格式: <prio>,<seq>,<ts_us>,-;<text>\n
recs = []
for line in body.split(b'\n'):
    m = re.match(rb'^(\d+),(\d+),(\d+),([^;]*);(.*)$', line)
    if m:
        recs.append((int(m.group(2)), int(m.group(3)), m.group(5).decode('utf-8', 'replace')))

print('records: %d, last ts=%d us (%.2f s), bytes=%d' %
      (len(recs), recs[-1][1] if recs else 0,
       (recs[-1][1] / 1e6) if recs else 0, len(body)))

open('/mnt/f/thor/work/dts-mainline/out/klog2.txt', 'w', encoding='utf-8').write(
    '\n'.join('[%9.3f] %s' % (r[1] / 1e6, r[2]) for r in recs))

print('\n=== 最后 15 条 ===')
for r in recs[-15:]:
    print('[%9.3f] %s' % (r[1] / 1e6, r[2]))

pats = ['dwc3', 'usb', 'phy', 'ufs', 'i2c', 'repeater', 'typec', 'extcon', 'ERROR', 'error', 'fail', 'defer']
print('\n=== 关键检索 ===')
for p in pats:
    hits = [r for r in recs if p in r[2]]
    print('\n--- %-10s %d 条 ---' % (p, len(hits)))
    for r in hits[:12]:
        print('[%9.3f] %s' % (r[1] / 1e6, r[2]))