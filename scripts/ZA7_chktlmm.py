#!/usr/bin/env python3
"""Verify the tlmm node in the final DTB is GPIO-only."""
import sys
sys.path.insert(0, '/mnt/f/thor/work/dts-mainline/scripts')
import libfdt

PATH = '/mnt/f/thor/work/dts-mainline/out/sm8475-xiaomi-thor-614b.dtb'
f = libfdt.Fdt(bytearray(open(PATH, 'rb').read()))
o = f.path_offset('/soc@0/pinctrl@f100000')
print('node found:', o >= 0)
for p in ('status', 'gpio-controller', 'interrupt-controller',
          '#interrupt-cells', 'wakeup-parent', 'compatible', 'reg'):
    try:
        v = f.getprop(o, p)
        if p in ('compatible', 'status'):
            txt = v.decode().strip('\0').replace('\0', ' | ')
        elif p == 'reg':
            import struct
            txt = ' '.join('0x%x' % x for x in struct.unpack('>4I', bytes(v)))
        else:
            txt = '(bool)' if not v else bytes(v).hex()
    except Exception:
        txt = '<absent>'
    print('  %-22s %s' % (p, txt))