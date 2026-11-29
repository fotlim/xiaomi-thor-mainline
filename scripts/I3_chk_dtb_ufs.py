import libfdt

print("=== DTB 里 ufshc 节点有哪些与供电/电源域相关的属性 ===")
fdt = libfdt.Fdt(bytearray(open('/mnt/f/thor/work/dts-mainline/out/sm8475-xiaomi-thor.dtb','rb').read()))
off = fdt.path_offset('/soc@0/ufshc@1d84000')
print('  node ok, offset =', off)
for prop in ('power-domains', 'power-domain-names', 'vcc-supply', 'vccq-supply', 'vdd-hba-supply', 'phys', 'reset-gpios', 'status'):
    try:
        v = fdt.getprop(off, prop)
        raw = bytes(v)
        print(f'  {prop:20s} = {raw.hex()}  ({len(raw)} bytes)')
    except Exception:
        print(f'  {prop:20s} = (缺失!)')

print()
print("=== PHY 节点 ===")
poff = fdt.path_offset('/soc@0/phy@1d80000')
for prop in ('power-domains', 'vdda-phy-supply', 'vdda-pll-supply', 'compatible', 'status'):
    try:
        v = fdt.getprop(poff, prop)
        raw = bytes(v)
        if prop == 'compatible':
            print(f'  {prop:18s} = {raw.decode(errors="replace")}')
        else:
            print(f'  {prop:18s} = {raw.hex()} ({len(raw)} bytes)')
    except Exception:
        print(f'  {prop:18s} = (缺失!)')