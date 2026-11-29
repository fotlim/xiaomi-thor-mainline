import libfdt
fdt = libfdt.Fdt(bytearray(open('/mnt/f/thor/work/dts-mainline/out/sm8475-xiaomi-thor.dtb','rb').read()))
names = [n for n in dir(fdt) if 'del' in n or 'path' in n or 'pack' in n or 'node' in n]
print('\n'.join(names))
print('--- size:', fdt.totalsize())
p = b'/chosen/framebuffer@b8000000'
off = fdt.path_offset(p)
print('offset of', p, '=', off)
print('node name:', fdt.get_name(off))
off2 = fdt.path_offset(b'/chosen')
print('chosen children:', fdt.first_subnode(off2))
print('string at:', fdt.get_name(fdt.first_subnode(off2)))