#!/usr/bin/env python3
"""Test variant: bind the sm8450 tlmm driver but WITHOUT interrupt-controller.

Previous results:
  - fallback + full interrupt-controller -> SError at 34 s (whole phone resets)
  - no fallback (614b.dtb)               -> driver absent, harmless, nothing works

This builds the missing combination: compatible gets the sm8450 fallback (so the
driver actually binds) while interrupt-controller / #interrupt-cells /
wakeup-parent are removed (so the suspect IRQ setup never runs).
"""
import sys, subprocess, os, struct
sys.path.insert(0, '/mnt/f/thor/work/dts-mainline/scripts')
import libfdt

SRC = '/mnt/f/thor/work/dts-mainline/out/sm8475-xiaomi-thor-614b.dtb'
DST = '/mnt/f/thor/work/dts-mainline/out/thor-tlmm3.dtb'
NODE = '/soc@0/pinctrl@f100000'

tmp = DST + '.slack'
r = subprocess.run(['dtc', '-q', '-I', 'dtb', '-O', 'dtb', '-p', '16384',
                    SRC, '-o', tmp], stderr=subprocess.DEVNULL)
if r.returncode != 0:
    print('dtc preprocess failed')
    sys.exit(1)

fdt = libfdt.Fdt(bytearray(open(tmp, 'rb').read()))
off = fdt.path_offset(NODE)
if off < 0:
    print('node not found')
    sys.exit(1)

# 1) GPIO only: status okay, drop the interrupt machinery
fdt.setprop_str(off, 'status', 'okay')
for prop in ('interrupt-controller', '#interrupt-cells', 'wakeup-parent'):
    try:
        fdt.delprop(off, prop)
        print('  removed', prop)
    except Exception:
        print('  %s already absent' % prop)

# 2) add the sm8450 fallback so the driver binds
compat = b'qcom,sm8475-tlmm\x00qcom,sm8450-tlmm\x00'
fdt.delprop(off, 'compatible')
fdt.setprop(off, 'compatible', compat)
print('  compatible = qcom,sm8475-tlmm | qcom,sm8450-tlmm')

open(DST, 'wb').write(bytes(fdt.as_bytearray()))

f = libfdt.Fdt(bytearray(open(DST, 'rb').read()))
o = f.path_offset(NODE)
print('\nreadback:')
for p in ('status', 'compatible', 'interrupt-controller', '#interrupt-cells',
          'wakeup-parent', 'gpio-controller', 'reg'):
    try:
        v = f.getprop(o, p)
        if p == 'compatible':
            txt = v.decode().strip('\0').replace('\0', ' | ')
        elif p == 'status':
            txt = v.decode().strip('\0')
        elif p == 'reg':
            txt = ' '.join('0x%x' % x for x in struct.unpack('>4I', bytes(v)))
        else:
            txt = '(bool)' if not v else bytes(v).hex()
    except Exception:
        txt = '<absent>'
    print('  %-22s %s' % (p, txt))