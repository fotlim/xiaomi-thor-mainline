#!/usr/bin/env python3
"""Peek at the raw snapshot bytes to see what 6.14 actually wrote."""
PATH = '/mnt/f/thor/work/dts-mainline/out/snap.bin'
SEG = 524288
N = 4

data = open(PATH, 'rb').read()
print('total', len(data))

for i in range(N):
    seg = data[i * SEG:(i + 1) * SEG]
    end = len(seg)
    while end > 0 and seg[end - 1] == 0:
        end -= 1
    head = seg[:240]
    printable = ''.join(chr(b) if 32 <= b < 127 else '.' for b in head)
    print('\n--- seg%d: %d non-zero bytes ---' % (i, end))
    print('hex :', head[:64].hex())
    print('text:', printable)