#!/bin/bash
# ZR18: BT step1 — enable uart20 (TLMM mux gpio76-79 via qup_uart20_default), power existing BT rails,
#       gpio-hog BT_EN(gpio81)/wl-reset(gpio80) high. Verify BT UART enumerates as tty.
set -o pipefail
K=/mnt/f/thor/work/kernels/linux-6.14
Q=$K/arch/arm64/boot/dts/qcom
O=/mnt/f/thor/work/dts-mainline/out
OUT="${1:-thor-bt1}"
cat > /tmp/_zr18.py <<'PY'
import sys
out=sys.argv[1]
src="/mnt/f/thor/work/dts-mainline/out/sm8475-xiaomi-thor.dts"
s=open(src,encoding="utf-8").read()
extra="""
/* ---- ZR18 BT step1 ---- */
/ { aliases { serial1 = &uart20; }; };
&tlmm {
  compatible = "qcom,sm8450-tlmm";
  status = "okay";
  gpio-reserved-ranges = <0 4>, <28 4>, <36 4>;
  bt_en: bt-en-hog { gpio-hog; gpios = <81 0>; output-high; line-name = "bt-en"; };
  wl_en: wl-en-hog { gpio-hog; gpios = <80 0>; output-high; line-name = "wl-en"; };
};
&uart20 { status = "okay"; };
&pm8350_s10 { regulator-always-on; };
&pm8350_s11 { regulator-always-on; };
&pm8350_s12 { regulator-always-on; };
&pm8350c_s1 { regulator-always-on; };
"""
open("/tmp/%s.dts"%out,"w",encoding="utf-8").write(s+extra)
print("wrote")
PY
python3 /tmp/_zr18.py "$OUT"
cpp -nostdinc -I "$K/include" -I "$Q" -I "$K/arch/arm64/boot/dts" -undef -D__DTS__ -x assembler-with-cpp -o /tmp/$OUT.cpp.dts /tmp/$OUT.dts 2>&1 | head -3
dtc -q -I dts -O dtb -o "$O/$OUT.dtb" /tmp/$OUT.cpp.dts 2>&1 | head -3
ls -l "$O/$OUT.dtb"
