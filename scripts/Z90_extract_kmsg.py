#!/usr/bin/env python3
"""Extract the real mainline kmsg prefix from each 512 KiB snapshot segment.

/dev/kmsg raw format per line:
    <level>,<seq>,<flags>,<timestamp>;<message>
where timestamp may be '-' before CONFIG_PRINTK_TIME kicks in.
The write ends at the first line that no longer matches (stale bytes beyond).
"""
import re, os

PATH = '/mnt/f/thor/work/dts-mainline/out/snap.bin'
OUT = '/mnt/f/thor/work/dts-mainline/out'
SEG = 524288
N = 4

pat = re.compile(rb'^\d+,\d+,-?\d+,[-0-9a-f]+;')

data = open(PATH, 'rb').read()

for i in range(N):
    seg = data[i * SEG:(i + 1) * SEG]
    end = len(seg)
    while end > 0 and seg[end - 1] == 0:
        end -= 1
    seg = seg[:end]

    pos = 0
    lines = []
    good = 0
    while pos < len(seg):
        nl = seg.find(b'\n', pos)
        if nl < 0:
            break
        line = seg[pos:nl]
        if not pat.match(line):
            break
        lines.append(line)
        pos = nl + 1
        good = pos

    txt = b'\n'.join(lines).decode('utf-8', 'replace')
    fp = os.path.join(OUT, 'kmsg-seg%d.txt' % i)
    open(fp, 'w', encoding='utf-8').write(txt)

    seqs = [int(l.split(b',')[1]) for l in lines]
    first = seqs[0] if seqs else 0
    last = seqs[-1] if seqs else 0
    print('seg%d: %d lines, %d bytes, seq %d -> %d -> %s'
          % (i, len(lines), good, first, last, fp))