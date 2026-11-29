import sys, struct, libfdt

MEM = [
    (0x00000000, 0x80000000, 0x00000000, 0x6a000000),
    (0x00000000, 0xf4600000, 0x00000000, 0x0ba00000),
    (0x00000008, 0x00000000, 0x00000000, 0x37500000),
    (0x00000009, 0x00000000, 0x00000001, 0x80000000),
    (0x00000008, 0x40000000, 0x00000000, 0x0c000000),
    (0x00000008, 0x37b00000, 0x00000000, 0x01e00000),
]

def dump(path, tag):
    fdt = libfdt.Fdt(bytearray(open(path, 'rb').read()))
    print(f"=== {tag}: {path} ===")
    try:
        off = fdt.path_offset('/memory')
    except Exception:
        # 找 memory@xxx
        off = -1
        node = fdt.first_subnode(0)
        while node and node > 0:
            nm = fdt.get_name(node)
            if nm.startswith('memory@'):
                off = node
                print('  node name =', nm)
                break
            node = fdt.next_subnode(node)
    if off is None or off < 0:
        print('  !! 没有 /memory 节点'); return False
    reg = bytes(fdt.getprop(off, 'reg'))
    cells = struct.unpack('>%dI' % (len(reg)//4), reg)
    print(f"  reg = {len(reg)} 字节 / {len(cells)} cells")
    for i in range(0, len(cells), 4):
        if i+3 < len(cells):
            print(f"    base=0x{cells[i]:08x}{cells[i+1]:08x} size=0x{cells[i+2]:08x}{cells[i+3]:08x}")
    pos = fdt.path_offset('/chosen')
    print('  bootargs =', fdt.getprop(pos, 'bootargs').as_str())
    return True

def setmem(src, dst):
    data = bytearray(open(src, 'rb').read())
    fdt = libfdt.Fdt(data)
    # 删掉所有 memory@ 节点，重建一个干净的
    root = 0
    node = fdt.first_subnode(root)
    victims = []
    while node and node > 0:
        nm = fdt.get_name(node)
        if nm.startswith('memory@'):
            victims.append(nm)
        node = fdt.next_subnode(node)
    for nm in victims:
        fdt.del_node(fdt.path_offset('/' + nm))
        print('  删掉旧 memory 节点:', nm)
    off = fdt.add_subnode(root, 'memory@80000000')
    fdt.setprop_str(off, 'device_type', 'memory')
    raw = b''.join(struct.pack('>4I', *r) for r in MEM)
    fdt.setprop(off, 'reg', raw)
    out = fdt.as_bytearray()
    open(dst, 'wb').write(bytes(out))
    print(f'  wrote {dst} ({len(out)} bytes)')

if __name__ == '__main__':
    dump('/mnt/f/thor/work/dts-mainline/out/thor-v3-panic.dtb', '我们的 thor DTB')
    print()
    dump('/mnt/f/thor/work/dts-mainline/out/diting-panic.dtb', 'diting DTB（原始）')
    print()
    print('=== 给 diting 补真实内存图 ===')
    setmem('/mnt/f/thor/work/dts-mainline/out/diting-panic.dtb',
           '/mnt/f/thor/work/dts-mainline/out/diting-mem-panic.dtb')
    print()
    dump('/mnt/f/thor/work/dts-mainline/out/diting-mem-panic.dtb', 'diting DTB（补内存后）')