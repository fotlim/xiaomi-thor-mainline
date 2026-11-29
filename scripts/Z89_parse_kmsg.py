#!/usr/bin/env python3
"""Parse the kmsg snapshots (raw /dev/kmsg format: 'level,seq,flags,ts;text')."""
import sys, re

PATH = '/mnt/f/thor/work/dts-mainline/out/snap.bin'
SEG = 524288
N = 4

data = open(PATH, 'rb').read()
print('total %d bytes' % len(data))

segs = []
for i in range(N):
    seg = data[i * SEG:(i + 1) * SEG]
    end = len(seg)
    while end > 0 and seg[end - 1] == 0:
        end -= 1
    txt = seg[:end].decode('utf-8', 'replace')
    segs.append(txt)
    print('seg%d: %d bytes' % (i, end))

# how far did each snapshot get in kernel time?
pat = re.compile(r'^(\d+),(\d+),(-?\d+),(-?\d+);')
for i, t in enumerate(segs):
    last = None
    for line in t.splitlines():
        m = pat.match(line)
        if m:
            last = m
    if last:
        ts = int(last.group(4))
        print('seg%d last kmsg record: seq=%s ts=%d.%06d' % (i, last.group(2), ts // 1000000, ts % 1000000))

print('\n\n################ seg3 (latest snapshot) ################\n')
print(segs[3][-9000:])