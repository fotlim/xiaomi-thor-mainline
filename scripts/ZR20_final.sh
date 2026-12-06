#!/bin/bash
# ZR20: final combined DTB - real TLMM + BT (serdev/hci_qca on uart20) + FTM5 touch on spi4
set -euo pipefail
K=/mnt/f/thor/work/kernels/linux-6.14
Q=$K/arch/arm64/boot/dts/qcom
O=/mnt/f/thor/work/dts-mainline/out
OUT="${1:-thor-final-dtb}"
# Reuse exactly the validated panel settings rather than the panel-less board DTS.
bash "$(dirname "$0")/ZR10_panel.sh" 2 0x13 50 >/dev/null
python3 - "$OUT" <<'PY'
import sys, os, re, secrets
# Never ship a fixed address across multiple handsets. Allow provisioning
# the device's own BD_ADDR, otherwise use a test-only locally assigned address.
addr=os.getenv('THOR_BT_ADDR')
if addr:
    if not re.fullmatch(r'(?:[0-9a-fA-F]{2}:){5}[0-9a-fA-F]{2}', addr):
        raise ValueError('invalid THOR_BT_ADDR')
    mac=bytes.fromhex(addr.replace(':',''))
    if mac[0] & 1 or not any(mac):
        raise ValueError('expected nonzero individual address')
else:
    mac=bytes([0x02])+secrets.token_bytes(5)
out=sys.argv[1]
s=open('/tmp/thor-panel-mt2-dm0x13-sh50.dts', encoding='utf-8').read()
extra="""
/* ================= ZR20 final: BT + touch ================= */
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
  ts_reset: ts-reset-state { pins = "gpio20"; function = "gpio"; drive-strength = <2>; bias-disable; output-low; };
  ts_int: ts-int-state { pins = "gpio21"; function = "gpio"; bias-pull-up; };
};
&pm8350_s10 { regulator-always-on; };
&pm8350_s11 { regulator-always-on; };
&pm8350_s12 { regulator-always-on; };
&pm8350c_s1 { regulator-always-on; };
/* ---- BT: uart20 serdev wcn6855 ---- */
&uart20 {
  status = "okay";
  uart-has-rtscts;
  interconnects = <&clk_virt MASTER_QUP_CORE_2 QCOM_ICC_TAG_ALWAYS
                   &clk_virt SLAVE_QUP_CORE_2 QCOM_ICC_TAG_ALWAYS>,
                  <&gem_noc MASTER_APPSS_PROC QCOM_ICC_TAG_ALWAYS
                   &config_noc SLAVE_QUP_2 QCOM_ICC_TAG_ALWAYS>,
                  <&aggre2_noc MASTER_QUP_2 QCOM_ICC_TAG_ALWAYS
                   &mc_virt SLAVE_EBI1 QCOM_ICC_TAG_ALWAYS>;
  interconnect-names = "qup-core", "qup-config", "qup-memory";
  bluetooth {
    compatible = "qcom,wcn6855-bt";
    enable-gpios = <&tlmm 81 0>;
    swctrl-gpios = <&tlmm 82 0>;
    local-bd-address = [BDADDR_LE];
    /* 3.0 Mbps: measured required. At 115200 the ROM never acks the first
     * EDL 0xfc00 TLV segment (tx timeout), while 3 Mbps completes fast. */
    max-speed = <3000000>;
    vddio-supply     = <&vddio_bt>;
    vddbtcxmx-supply = <&vddbtcxmx_bt>;
    vddrfacmn-supply = <&vddrfacmn_bt>;
    vddrfa0p8-supply = <&vddrfa0p8_bt>;
    vddrfa1p7-supply = <&vddrfa1p7_bt>;
    vddrfa1p2-supply = <&vddrfa1p2_bt>;
  };
};
/* ---- touch: FTM5 on spi4 ---- */
/* Vendor pin group 0xd9 muxes all four pins, including CS19, to QUP4. */
&qup_spi4_data_clk { drive-strength = <6>; bias-disable; };
&spi4 {
  status = "okay";
  /* Keep inherited GPI TX/RX channels and the native chip-select. */
  touchscreen@0 {
    compatible = "st,fts5";
    reg = <0>;
    spi-max-frequency = <1000000>;
    pinctrl-names = "default";
    pinctrl-0 = <&ts_reset &ts_int>;
    reset-gpios = <&tlmm 20 GPIO_ACTIVE_LOW>; /* driver asserts logical 1 = physical low */
    interrupt-parent = <&tlmm>;
    interrupts = <21 IRQ_TYPE_LEVEL_LOW>;
    vdd-supply = <&pm8350c_l2>;
    avdd-supply = <&pm8350c_l9>;
  };
};
"""
open("/tmp/%s.dts"%out,"w",encoding="utf-8").write(s+extra.replace('BDADDR_LE', mac[::-1].hex(' ')))
print("wrote")
PY
cpp -nostdinc -I "$K/include" -I "$Q" -I "$K/arch/arm64/boot/dts" -undef -D__DTS__ -x assembler-with-cpp -o "/tmp/$OUT.cpp.dts" "/tmp/$OUT.dts"
dtc -q -I dts -O dtb -o "$O/$OUT.dtb" "/tmp/$OUT.cpp.dts"
ls -l "$O/$OUT.dtb"
