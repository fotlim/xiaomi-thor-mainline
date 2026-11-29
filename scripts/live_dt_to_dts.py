#!/usr/bin/env python3
# live_dt_to_dts.py: 把从手机 /proc/device-tree 打出来的 tar 还原成 DTS 文本
#
# 用法: live_dt_to_dts.py <tar> <输出.dts>
import sys, tarfile, os, io

SRC = sys.argv[1] if len(sys.argv) > 1 else '/mnt/f/thor/work/dts-mainline/ref/live-dt.tar'
OUT = sys.argv[2] if len(sys.argv) > 2 else '/mnt/f/thor/work/dts-mainline/out/vendor-live-dt.dts'

tf = tarfile.open(SRC, 'r:')
# 先建一个 内存里的树：path -> [(名字, bytes)] 或子节点列表
nodes = {}          # path -> dict('props': {name: bytes}, 'children': set)
for m in tf.getmembers():
    p = os.path.normpath(m.name)
    if p in ('.', ''):
        continue
    parent = os.path.dirname(p) or '.'
    if m.isdir():
        nodes.setdefault(p, {'props': {}, 'children': set()})
        nodes.setdefault(parent, {'props': {}, 'children': set()})['children'].add(os.path.basename(p))
    elif m.isfile():
        nodes.setdefault(parent, {'props': {}, 'children': set()})
        with tf.extractfile(m) as f:
            nodes[parent]['props'][os.path.basename(p)] = f.read()
    # 符号链接忽略

print('节点数: %d' % len(nodes))

def enc(v):
    if v and v[-1] == 0:
        body = v[:-1]
        if all(32 <= c < 127 for c in body) or not body:
            return '"%s"' % body.decode('utf-8', 'replace').replace('"', '\\"')
    if v and len(v) % 4 == 0:
        vals = [int.from_bytes(v[i:i+4], 'big') for i in range(0, len(v), 4)]
        return '<%s>' % ' '.join('0x%x' % x for x in vals)
    return '[%s]' % ' '.join('%02x' % b for b in v)

lines = []
def emit(path, depth):
    ind = '\t' * depth
    d = nodes[path]
    name = os.path.basename(path) if path != '.' else ''
    if depth == 0:
        lines.append('/dts-v1/;')
        lines.append('')
        lines.append('/ {')
        depth = 0
    else:
        lines.append('%s%s {' % (ind, name))
    for k in sorted(d['props']):
        lines.append('%s\t%s = %s;' % (ind, k, enc(d['props'][k])))
    for c in sorted(d['children']):
        emit(os.path.normpath(os.path.join(path, c)), depth + 1)
    lines.append('%s};' % ind)

emit('.', 0)
open(OUT, 'w', encoding='utf-8').write('\n'.join(lines) + '\n')
print('写出 %s（%d 字节，%d 行）' % (OUT, os.path.getsize(OUT), len(lines)))