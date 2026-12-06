#!/bin/bash
# ZR16d: touch-probe DTB KEEPING dmas (geni-spi DMA mode). For A2 DMA retry.
set -o pipefail
K=/mnt/f/thor/work/kernels/linux-6.14
Q=$K/arch/arm64/boot/dts/qcom
O=/mnt/f/thor/work/dts-mainline/out
OUT="${1:-thor-touch-dma}"
cat > /tmp/_zr16d.py <<'PY'
import sys
out=sys.argv[1]
src="/mnt/f/thor/work/dts-mainline/out/sm8475-xiaomi-thor.dts"
s=open(src,encoding="utf-8").read()
extra="""
/* ZR16d: touch probe keep dmas (DMA mode) */
&pm8350c_l2 { regulator-boot-on; regulator-always-on; };
&pm8350c_l9 { regulator-boot-on; regulator-always-on; };
&spi4 {
  status = "okay";
  /delete-property/ pinctrl-names;
  /delete-property/ pinctrl-0;
  spidev@0 {
    compatible = "rohm,dh2228fv";
    reg = <0>;
    spi-max-frequency = <12000000>;
  };
};
"""
open("/tmp/%s.dts"%out,"w",encoding="utf-8").write(s+extra)
print("wrote /tmp/%s.dts"%out)
PY
python3 /tmp/_zr16d.py "$OUT"
cpp -nostdinc -I "$K/include" -I "$Q" -I "$K/arch/arm64/boot/dts" -undef -D__DTS__ -x assembler-with-cpp -o /tmp/$OUT.cpp.dts /tmp/$OUT.dts 2>&1 | head -3
dtc -q -I dts -O dtb -o "$O/$OUT.dtb" /tmp/$OUT.cpp.dts 2>&1 | head -3
ls -l "$O/$OUT.dtb"
