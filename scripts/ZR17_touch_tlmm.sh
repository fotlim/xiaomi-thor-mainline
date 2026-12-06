#!/bin/bash
# ZR17: touch with real TLMM. Enable qcom,sm8450-tlmm + gpio-reserved-ranges; keep spi4 pinctrl
#       (muxes gpio16/17/18/19 -> qup4); power pm8350c_l2/l9; spidev@0 for probe. DMA kept.
set -o pipefail
K=/mnt/f/thor/work/kernels/linux-6.14
Q=$K/arch/arm64/boot/dts/qcom
O=/mnt/f/thor/work/dts-mainline/out
OUT="${1:-thor-touch-tlmm}"
cat > /tmp/_zr17.py <<'PY'
import sys
out=sys.argv[1]
src="/mnt/f/thor/work/dts-mainline/out/sm8475-xiaomi-thor.dts"
s=open(src,encoding="utf-8").read()
extra="""
/* ---- ZR17: real TLMM for touch ---- */
&tlmm {
  compatible = "qcom,sm8450-tlmm";
  status = "okay";
  gpio-reserved-ranges = <0 4>, <28 4>, <36 4>;
  ts_rst: ts-rst-hog { gpio-hog; gpios = <20 0>; output-high; line-name = "ts-rst"; };
};
&pm8350c_l2 { regulator-boot-on; regulator-always-on; };
&pm8350c_l9 { regulator-boot-on; regulator-always-on; };
&spi4 {
  status = "okay";
  /* GPIO19 as GPIO chip-select (cs-gpios) to avoid native-CS conflict; only data/clk in pinctrl */
  pinctrl-0 = <&qup_spi4_data_clk>;
  cs-gpios = <&tlmm 19 1>;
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
python3 /tmp/_zr17.py "$OUT"
cpp -nostdinc -I "$K/include" -I "$Q" -I "$K/arch/arm64/boot/dts" -undef -D__DTS__ -x assembler-with-cpp -o /tmp/$OUT.cpp.dts /tmp/$OUT.dts 2>&1 | head -3
dtc -q -I dts -O dtb -o "$O/$OUT.dtb" /tmp/$OUT.cpp.dts 2>&1 | head -3
ls -l "$O/$OUT.dtb"
