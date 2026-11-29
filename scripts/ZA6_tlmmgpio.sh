#!/bin/bash
# ZA6: tlmm variant with interrupt-controller removed (GPIO only).
#
# The sm8450 pinctrl driver still crashes with SError even after correcting the
# base address, so the fault is likely in the interrupt-controller part of the
# probe (wakeup-parent / pdc wiring / mux of the IRQ line), not in the GPIO
# register block.  Try binding it as a plain GPIO controller first.
set -e
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
N=/soc@0/pinctrl@f100000

python3 "$S/dtb_variant.py" "$O/sm8475-xiaomi-thor-614b.dtb" "$O/thor-tlmm2.dtb" \
	--set "$N/status=okay" \
	--del "$N/interrupt-controller" \
	--del "$N/#interrupt-cells" \
	--del "$N/wakeup-parent" 2>&1

python3 - "$O/thor-tlmm2.dtb" <<'PY'
import sys, struct
sys.path.insert(0, '/mnt/f/thor/work/dts-mainline/scripts')
import libfdt
f = libfdt.Fdt(bytearray(open(sys.argv[1], 'rb').read()))
o = f.path_offset('/soc@0/pinctrl@f100000')
print('node:', o >= 0)
for p in ('status', 'interrupt-controller', 'wakeup-parent', '#interrupt-cells', 'gpio-controller'):
    try:
        v = f.getprop(o, p)
        print('  %-22s %s' % (p, (v.decode().strip(chr(0)) if v else '(bool)')))
    except Exception:
        print('  %-22s <absent>' % p)
PY