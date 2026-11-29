#!/usr/bin/env python3
"""把一个 dtb 的 /memory 节点换成真实内存图（thor 12GB 的 6 段）。

用法: dtb_setmem.py <in.dtb> <out.dtb>
"""
import sys, struct, subprocess, libfdt, os

MEM = [
    (0x00000000, 0x80000000, 0x00000000, 0x6a000000),
    (0x00000000, 0xf4600000, 0x00000000, 0x0ba00000),
    (0x00000008, 0x00000000, 0x00000000, 0x37500000),
    (0x00000009, 0x00000000, 0x00000001, 0x80000000),
    (0x00000008, 0x40000000, 0x00000000, 0xc0000000),
    (0x00000008, 0x37b00000, 0x00000000, 0x01e00000),
]

# 实验开关：只用第一段（1.7 GB），用来排查「高段内存在这台机器上可用吗」
if os.environ.get('THOR_MEM_FIRST_ONLY'):
    MEM = MEM[:1]

def children(fdt, parent):
    out = []
    try:
        node = fdt.first_subnode(parent)
    except Exception:
        return out
    while True:
        try:
            out.append(node)
            node = fdt.next_subnode(node)
        except Exception:
            break
    return out

def main():
    src, dst = sys.argv[1], sys.argv[2]
    tmp = dst + '.slack'
    r = subprocess.run(['dtc', '-q', '-I', 'dtb', '-O', 'dtb', '-p', '16384',
                        src, '-o', tmp], stderr=subprocess.DEVNULL)
    if r.returncode != 0:
        print('dtc 预处理失败'); return 1
    fdt = libfdt.Fdt(bytearray(open(tmp, 'rb').read()))

    names = []
    for off in children(fdt, 0):
        nm = fdt.get_name(off)
        if nm.startswith('memory'):
            names.append(nm)
    for nm in names:
        print('  删除旧节点 /' + nm)
        fdt.del_node(fdt.path_offset('/' + nm))

    off = fdt.add_subnode(0, 'memory@80000000')
    fdt.setprop_str(off, 'device_type', 'memory')
    raw = b''.join(struct.pack('>4I', *r) for r in MEM)
    fdt.setprop(off, 'reg', raw)
    out = bytes(fdt.as_bytearray())
    open(dst, 'wb').write(out)
    print(f'  wrote {dst} ({len(out)} bytes)')

    # 回读
    f2 = libfdt.Fdt(bytearray(open(dst, 'rb').read()))
    o = f2.path_offset('/memory@80000000')
    reg = bytes(f2.getprop(o, 'reg'))
    cells = struct.unpack('>%dI' % (len(reg)//4), reg)
    print(f'  回读: {len(cells)} cells')
    for i in range(0, len(cells), 4):
        print(f'    0x{cells[i]:08x}{cells[i+1]:08x} + 0x{cells[i+2]:08x}{cells[i+3]:08x}')
    return 0

sys.exit(main())