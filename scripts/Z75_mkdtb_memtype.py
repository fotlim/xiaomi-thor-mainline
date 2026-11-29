#!/usr/bin/env python3
"""Give the ramoops node a non-cached mapping: mem-type = <1> (MEM_TYPE_NONCACHED).

Without no-map the reserved region is still pfn_valid, so persistent_ram takes
the vmap() path; mem-type 1 then selects pgprot_noncached, which writes straight
through to DRAM and therefore survives a PSCI SYSTEM_RESET.

Usage: Z75_mkdtb_memtype.py <in.dtb> <out.dtb>
"""
import sys, struct, subprocess, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import libfdt

NODE = '/reserved-memory/ramoops@a7000000'


def main():
    if len(sys.argv) < 3:
        print(__doc__)
        return 1
    src, dst = sys.argv[1], sys.argv[2]

    tmp = dst + '.slack'
    r = subprocess.run(['dtc', '-q', '-I', 'dtb', '-O', 'dtb', '-p', '8192',
                        src, '-o', tmp], stderr=subprocess.DEVNULL)
    if r.returncode != 0:
        print('dtc preprocess failed', r.returncode)
        return 1

    fdt = libfdt.Fdt(bytearray(open(tmp, 'rb').read()))
    off = fdt.path_offset(NODE)
    if off < 0:
        print('node not found:', NODE)
        return 1

    for prop in ('mem-type', 'unbuffered'):
        try:
            fdt.delprop(off, prop)
        except Exception:
            pass

    fdt.setprop(off, 'mem-type', struct.pack('>I', 1))
    print('  set', NODE, 'mem-type = <1> (NONCACHED)')

    try:
        print('  mem-type readback =', struct.unpack('>I', fdt.getprop(off, 'mem-type'))[0])
    except Exception as e:
        print('  readback failed:', e)

    open(dst, 'wb').write(bytes(fdt.as_bytearray()))
    print('wrote', dst, len(fdt.as_bytearray()), 'bytes')
    return 0


sys.exit(main())