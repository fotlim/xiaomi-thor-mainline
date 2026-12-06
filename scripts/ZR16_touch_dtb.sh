#!/bin/bash
# ZR16: touch-probe DTB. Enable geni-SPI4(spi@990000) + spidev@0 WITHOUT pinctrl/dma (avoid TLMM),
#       power touch rails pm8350c_l2(1.8V vdd)/l9(3.3V avdd). For A2 "pre-mux gamble" SPI probe.
set -o pipefail
K=/mnt/f/thor/work/kernels/linux-6.14
Q=$K/arch/arm64/boot/dts/qcom
O=/mnt/f/thor/work/dts-mainline/out
OUT="${1:-thor-touch}"
python3 - "$OUT" <<"PY"
import sys
out=sys.argv[1]
src="/mnt/f/thor/work/dts-mainline/out/sm8475-xiaomi-thor.dts"
s=open(src,encoding="utf-8").read()
extra="""
/* ---- touch probe additions (ZR16) ---- */
&pm8350c_l2 { regulator-boot-on; regulator-always-on; };
&pm8350c_l9 { regulator-boot-on; regulator-always-on; };
&spi4 {
  status = "okay";
  /delete-property/ pinctrl-names;
  /delete-property/ pinctrl-0;
  /delete-property/ dmas;
  /delete-property/ dma-names;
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
cpp -nostdinc -I "$K/include" -I "$Q" -I "$K/arch/arm64/boot/dts" -undef -D__DTS__ -x assembler-with-cpp -o /tmp/$OUT.cpp.dts /tmp/$OUT.dts 2>&1 | head -3
dtc -q -I dts -O dtb -o "$O/$OUT.dtb" /tmp/$OUT.cpp.dts 2>&1 | head -3
ls -l "$O/$OUT.dtb"
dtc -I dtb -O dts "$O/$OUT.dtb" 2>/dev/null | grep -E 'spi@990000|spidev|regulator-always-on' | head -6
