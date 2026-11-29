#!/usr/bin/env python3
"""Add no-map to /reserved-memory/splash_region@b8000000.

Without no-map the region stays in the linear map and is registered in the
iomem_resource tree, so simple-framebuffer's request_mem_region() fails:
    simple-framebuffer b8000000.framebuffer: [drm] could not acquire memory region
and the console pipeline never comes up -> every later printk hangs.

With no-map the region is removed from memblock/iomem, request_mem_region()
succeeds, and the kernel simply must not allocate it -- which is exactly what
we want for a framebuffer.

Usage: Z91_splash_nomap.py <in.dtb> <out.dtb>
"""
import sys, subprocess, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import libfdt

NODE = '/reserved-memory/splash_region@b8000000'


def main():
    if len(sys.argv) < 3:
        print(__doc__)
        return 1
    src, dst = sys.argv[1], sys.argv[2]

    tmp = dst + '.slack'
    r = subprocess.run(['dtc', '-q', '-I', 'dtb', '-O', 'dtb', '-p', '8192',
                        src, '-o', tmp], stderr=subprocess.DEVNULL)
    if r.returncode != 0:
        print('dtc preprocess failed')
        return 1

    fdt = libfdt.Fdt(bytearray(open(tmp, 'rb').read()))
    off = fdt.path_offset(NODE)
    if off < 0:
        print('node not found:', NODE)
        return 1

    fdt.setprop(off, 'no-map', b'')
    print('  set', NODE, 'no-map')
    try:
        fdt.getprop(off, 'no-map')
        print('  readback ok')
    except Exception as e:
        print('  readback failed:', e)

    open(dst, 'wb').write(bytes(fdt.as_bytearray()))
    print('wrote', dst)
    return 0


sys.exit(main())