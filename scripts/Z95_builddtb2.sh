#!/bin/bash
# Z95: compile the one DTS directly with cpp + dtc (avoids the kbuild path mess).
set -e
K=/home/builder/thor-mainline/linux
O=/mnt/f/thor/work/dts-mainline/out
SRC=$K/arch/arm64/boot/dts/qcom/sm8475-xiaomi-thor.dts
TMP=/tmp/thor-one.dts
OUTDB=$O/sm8475-xiaomi-thor-fresh.dtb

cd "$K" || exit 1

cpp -nostdinc \
	-I "$K/include" \
	-I "$K/arch/arm64/boot/dts/qcom" \
	-I "$K/arch/arm64/boot/dts" \
	-undef -D__DTS__ -x assembler-with-cpp \
	-o "$TMP" "$SRC" 2>&1 | head -20

dtc -q -I dts -O dtb -o "$OUTDB" "$TMP" 2>&1 | head -20

ls -l "$OUTDB"
python3 - "$OUTDB" <<'PY'
import sys
sys.path.insert(0, '/mnt/f/thor/work/dts-mainline/scripts')
import libfdt
f = libfdt.Fdt(bytearray(open(sys.argv[1], 'rb').read()))
for p in ('/reserved-memory/splash_region@b8000000',
          '/reserved-memory/ramoops@a7000000',
          '/chosen/framebuffer@b8000000'):
    o = f.path_offset(p)
    print(p, '->', 'found' if o >= 0 else 'MISSING')
    if o < 0:
        continue
    try:
        reg = bytes(f.getprop(o, 'reg'))
        import struct
        c = struct.unpack('>%dI' % (len(reg) // 4), reg)
        print('   reg:', ' '.join('0x%x' % x for x in c))
    except Exception as e:
        print('   reg: n/a', e)
    for prop in ('no-map', 'record-size', 'console-size', 'mem-type'):
        try:
            v = f.getprop(o, prop)
            print('   %s: %s' % (prop, (b'' if v == b'' else v).hex() or 'present'))
        except Exception:
            pass
PY