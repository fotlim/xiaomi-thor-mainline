import sys, libfdt

fdt = libfdt.Fdt(bytearray(open('/mnt/f/thor/work/dts-mainline/out/sm8475-xiaomi-thor.dtb','rb').read()))

def walk(off, path, out):
    try:
        node = fdt.first_subnode(off)
    except Exception:
        return
    while True:
        try:
            nm = fdt.get_name(node)
        except Exception:
            break
        full = path + '/' + nm
        out.append(full)
        walk(node, full, out)
        try:
            node = fdt.next_subnode(node)
        except Exception:
            break

out = []
walk(0, '', out)
print('=== 含 ufs / phy 的节点路径 ===')
for p in out:
    if 'ufs' in p.lower() or ('phy@1d' in p):
        print(' ', p)
print()
print('=== 这些节点的 status ===')
for p in out:
    if 'ufs' in p.lower():
        try:
            st = fdt.getprop(fdt.path_offset(p), 'status').as_str()
        except Exception:
            st = '(无 status)'
        print(f'  {p} -> {st}')