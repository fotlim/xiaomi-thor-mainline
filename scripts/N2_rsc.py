import libfdt

f = libfdt.Fdt(bytearray(open('/mnt/f/thor/work/dts-mainline/out/sm8475-xiaomi-thor.dtb','rb').read()))

def props(off):
    out = []
    try:
        p = f.first_property_offset(off)
    except Exception:
        return out
    while True:
        try:
            pr = f.get_property_by_offset(p)
            out.append((pr.name, bytes(pr)))
            p = f.next_property_offset(p)
        except Exception:
            break
    return out

def resolve(ph):
    try:
        off = f.node_offset_by_phandle(ph)
        path = f.get_path(off)
        try:
            st = f.getprop(off, 'status').as_str()
        except Exception:
            st = '(默认 enabled)'
        return path, st
    except Exception:
        return None, None

for node in ('/soc@0/rsc@17a00000', '/soc@0/rsc@17a00000/clock-controller',
             '/soc@0/clock-controller@100000', '/interconnect-0', '/interconnect-1'):
    try:
        off = f.path_offset(node)
    except Exception:
        print(f'--- {node}: 不存在'); continue
    print(f'--- {node} ---')
    for name, raw in props(off):
        if name in ('clocks', 'power-domains', 'resets', 'parent', 'interrupts-extended', 'interrupts'):
            vals = [int.from_bytes(raw[i:i+4], 'big') for i in range(0, len(raw) - 3, 4)]
            res = []
            for v in vals:
                if 0 < v <= 0x1000:
                    p, st = resolve(v)
                    if p:
                        res.append(f'{p} [{st}]')
            print(f'   {name:20s} = ' + ('; '.join(sorted(set(res))) if res else raw.hex()))
        elif name in ('compatible', 'status'):
            print(f'   {name:20s} = {raw.decode(errors="replace")}')
    print()