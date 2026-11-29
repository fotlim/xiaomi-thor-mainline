#!/usr/bin/env python3
"""Parse the 4 x 512 KiB kmsg snapshots dumped from the mtdoops partition."""
import sys

PATH = '/mnt/f/thor/work/dts-mainline/out/snap.bin'
SEG = 524288
N = 4

data = open(PATH, 'rb').read()
print('total %d bytes' % len(data))

for i in range(N):
    seg = data[i * SEG:(i + 1) * SEG]
    end = len(seg)
    while end > 0 and seg[end - 1] == 0:
        end -= 1
    print('\n=== seg%d : %d non-zero bytes ===' % (i, end))
    if end == 0:
        print('  (empty)')
        continue
    text = seg[:end].decode('utf-8', 'replace')
    print(text[-4000:])