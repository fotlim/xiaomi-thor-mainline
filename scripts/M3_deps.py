import libfdt

f = libfdt.Fdt(bytearray(open('/mnt/f/thor/work/dts-mainline/out/sm8475-xiaomi-thor.dtb','rb').read()))
p = f.path_offset('/soc@0/ufshc@1d84000')

def prop_names(off):
    names = []
    try:
        prop = f.first_property_offset(off)
    except Exception:
        return names
    while True:
        try:
            names.append(f.get_property_by_offset(prop).name)
            prop = f.next_property_offset(prop)
        except Exception:
            break
    return names

def node_name_by_phandle(ph):
    try:
        off = f.node_offset_by_phandle(ph)
        path = f.get_path(off)
        try:
            st = f.getprop(off, 'status').as_str()
        except Exception:
            st = '(默认 enabled)'
        try:
            comp = bytes(f.getprop(off, 'compatible')).split(b'\0')[0].decode()
        except Exception:
            comp = '?'
        return path, st, comp
    except Exception:
        return None, None, None

print('=== ufshc 节点的全部属性 ===')
for n in prop_names(p):
    print('  ', n)

print()
print('=== 依赖的 phandle 指向谁 / 是否 enabled ===')
for n in ('clocks', 'resets', 'power-domains', 'phys', 'iommus', 'interconnects',
          'vcc-supply', 'vccq-supply', 'vdd-hba-supply', 'vddp-ref-clk-supply'):
    try:
        raw = bytes(f.getprop(p, n))
    except Exception:
        print(f'  {n:20s} (无)')
        continue
    # 粗略解析：4 字节对齐，把看起来像 phandle 的值解析出来
    vals = [int.from_bytes(raw[i:i+4], 'big') for i in range(0, len(raw) - 3, 4)]
    resolved = []
    for v in vals:
        if v <= 0 or v > 0x1000:
            continue
        path, st, comp = node_name_by_phandle(v)
        if path:
            resolved.append(f'{path} [{st}] <{comp}>')
    print(f'  {n:20s} -> ' + ('; '.join(sorted(set(resolved))) if resolved else '(未解析)'))