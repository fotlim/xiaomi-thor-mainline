#!/bin/bash
# ZA5: compile our updated DTS (with the TLMM reg fix) against linux-6.14.
set -e
K=/mnt/f/thor/work/kernels/linux-6.14
OUT=/mnt/f/thor/work/dts-mainline/out
Q=$K/arch/arm64/boot/dts/qcom

cp -f "$OUT/sm8475-xiaomi-thor.dts" "$Q/sm8475-xiaomi-thor.dts"

cd "$K"
cpp -nostdinc -I "$K/include" -I "$Q" -I "$K/arch/arm64/boot/dts" \
	-undef -D__DTS__ -x assembler-with-cpp \
	-o /tmp/thor614b.dts "$Q/sm8475-xiaomi-thor.dts" 2>&1 | head -20

dtc -q -I dts -O dtb -o "$OUT/sm8475-xiaomi-thor-614b.dtb" /tmp/thor614b.dts 2>&1 | head -20
ls -l "$OUT/sm8475-xiaomi-thor-614b.dtb"

python3 - "$OUT/sm8475-xiaomi-thor-614b.dtb" <<'PY'
import sys, struct
sys.path.insert(0, '/mnt/f/thor/work/dts-mainline/scripts')
import libfdt
f = libfdt.Fdt(bytearray(open(sys.argv[1], 'rb').read()))
o = f.path_offset('/soc@0/pinctrl@f100000')
print('tlmm node found:', o >= 0)
if o >= 0:
    print('  compatible:', f.getprop(o, 'compatible').decode().strip(chr(0)).replace(chr(0), ' | '))
    reg = struct.unpack('>4I', bytes(f.getprop(o, 'reg')))
    print('  reg: 0x%x 0x%x 0x%x 0x%x' % reg)
PY