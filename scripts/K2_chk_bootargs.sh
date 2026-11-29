#!/bin/bash
python3 - <<'PY'
import libfdt
f = libfdt.Fdt(bytearray(open('/home/builder/thor-mainline/logdump/dtb2.dtb','rb').read()))
print('bootargs =', f.getprop(f.path_offset('/chosen'), 'bootargs').as_str())
PY