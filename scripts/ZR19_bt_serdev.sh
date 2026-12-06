#!/bin/bash
# ZR19: BT via serdev. uart20 (qcom,geni-uart, PIO no dmas) + child bluetooth{qcom,wcn6855-bt}
#       enable-gpios=81 swctrl=82, 6 vdd supplies (fixed proxies always-on), firmware-name hpbtfw20/hpnv20.
#       PMIC BT rails always-on; GPIO80 wl-reset hog high (bt 81/82 left to hci_qca).
set -o pipefail
K=/mnt/f/thor/work/kernels/linux-6.14
Q=$K/arch/arm64/boot/dts/qcom
O=/mnt/f/thor/work/dts-mainline/out
OUT="${1:-thor-btser}"
cat > /tmp/_zr19.py <<'PY'
import sys
out=sys.argv[1]
src="/mnt/f/thor/work/dts-mainline/out/sm8475-xiaomi-thor.dts"
s=open(src,encoding="utf-8").read()
extra="""
/* ---- ZR19 BT serdev ---- */
/ {
  aliases { serial1 = &uart20; };
  vddio_bt: reg-bt-vddio { compatible="regulator-fixed"; regulator-name="vddio"; regulator-min-microvolt=<1800000>; regulator-max-microvolt=<1800000>; regulator-always-on; };
  vddbtcxmx_bt: reg-bt-btcxmx { compatible="regulator-fixed"; regulator-name="vddbtcxmx"; regulator-min-microvolt=<1904000>; regulator-max-microvolt=<1904000>; regulator-always-on; };
  vddrfacmn_bt: reg-bt-rfacmn { compatible="regulator-fixed"; regulator-name="vddrfacmn"; regulator-min-microvolt=<968000>; regulator-max-microvolt=<968000>; regulator-always-on; };
  vddrfa0p8_bt: reg-bt-rfa0p8 { compatible="regulator-fixed"; regulator-name="vddrfa0p8"; regulator-min-microvolt=<880000>; regulator-max-microvolt=<880000>; regulator-always-on; };
  vddrfa1p7_bt: reg-bt-rfa1p7 { compatible="regulator-fixed"; regulator-name="vddrfa1p7"; regulator-min-microvolt=<1896000>; regulator-max-microvolt=<1896000>; regulator-always-on; };
  vddrfa1p2_bt: reg-bt-rfa1p2 { compatible="regulator-fixed"; regulator-name="vddrfa1p2"; regulator-min-microvolt=<1296000>; regulator-max-microvolt=<1296000>; regulator-always-on; };
};
&tlmm {
  compatible = "qcom,sm8450-tlmm";
  status = "okay";
  gpio-reserved-ranges = <0 4>, <28 4>, <36 4>;
  wl_en: wl-en-hog { gpio-hog; gpios = <80 0>; output-high; line-name="wl-en"; };
};
&pm8350_s10 { regulator-always-on; };
&pm8350_s11 { regulator-always-on; };
&pm8350_s12 { regulator-always-on; };
&pm8350c_s1 { regulator-always-on; };
&uart20 {
  status = "okay";
  uart-has-rtscts;
  dmas = <&gpi_dma2 0 5 QCOM_GPI_UART>, <&gpi_dma2 1 5 QCOM_GPI_UART>;
  dma-names = "tx", "rx";
  bluetooth {
    compatible = "qcom,wcn6855-bt";
    enable-gpios = <&tlmm 81 0>;   /* BT_EN active high */
    swctrl-gpios = <&tlmm 82 0>;   /* SW_CTRL */
    firmware-name = "qcom/qca6490/hpbtfw20.tlv", "qcom/qca6490/hpnv20.bin";
    vddio-supply     = <&vddio_bt>;
    vddbtcxmx-supply = <&vddbtcxmx_bt>;
    vddrfacmn-supply = <&vddrfacmn_bt>;
    vddrfa0p8-supply = <&vddrfa0p8_bt>;
    vddrfa1p7-supply = <&vddrfa1p7_bt>;
    vddrfa1p2-supply = <&vddrfa1p2_bt>;
    max-speed = <115200>;
  };
};
"""
open("/tmp/%s.dts"%out,"w",encoding="utf-8").write(s+extra)
print("wrote")
PY
python3 /tmp/_zr19.py "$OUT"
cpp -nostdinc -I "$K/include" -I "$Q" -I "$K/arch/arm64/boot/dts" -undef -D__DTS__ -x assembler-with-cpp -o /tmp/$OUT.cpp.dts /tmp/$OUT.dts 2>&1 | head -3
dtc -q -I dts -O dtb -o "$O/$OUT.dtb" /tmp/$OUT.cpp.dts 2>&1 | head -3
ls -l "$O/$OUT.dtb"
