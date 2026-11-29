import libfdt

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
        out.append((full, node))
        walk(node, full, out)
        try:
            node = fdt.next_subnode(node)
        except Exception:
            break

out = []
walk(0, '', out)

print('=== 所有 phy@ 节点及其状态 / compatible ===')
for p, off in out:
    nm = p.rsplit('/', 1)[-1]
    if nm.startswith('phy@') or nm.startswith('phy-'):
        try:
            st = fdt.getprop(off, 'status').as_str()
        except Exception:
            st = '(无 status = 默认 enabled)'
        try:
            comp = fdt.getprop(off, 'compatible').as_str()
        except Exception:
            comp = '?'
        print(f'  {p}')
        print(f'     status={st}  compatible={comp}')

print()
print('=== 其他可能被新驱动绑定的节点（i2c/spi/mdss/pcie）===')
for p, off in out:
    nm = p.rsplit('/', 1)[-1]
    if any(k in nm for k in ('pcie', 'mdss', 'dsi', 'dp@', 'i2c@', 'spi@')):
        try:
            st = fdt.getprop(off, 'status').as_str()
        except Exception:
            st = '(无 status)'
        print(f'  {p}  status={st}')