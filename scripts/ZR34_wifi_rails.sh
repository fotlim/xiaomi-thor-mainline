#!/bin/bash
# WiFi B + always-on PMIC rails (no WCN pwrseq yet): test whether WCN6855
# powers up from bootloader/rail defaults and trains PCIe0.
set -euo pipefail
S=$(cd "$(dirname "$0")" && pwd)
K=/mnt/f/thor/work/kernels/linux-6.14
Q=$K/arch/arm64/boot/dts/qcom
O=/mnt/f/thor/work/dts-mainline/out
OUT="${1:-thor-wifi-b-rails}"

THOR_BT_ADDR=${THOR_BT_ADDR:-02:e8:fa:bb:ed:5f} bash "$S/ZR31_wifi.sh" b "${OUT}-base" >/dev/null
python3 - "/tmp/${OUT}-base.dts" "/tmp/$OUT.dts" <<'PY'
import sys
s = open(sys.argv[1], encoding='utf-8').read()
extra = r'''
/* PMR735A (pmic-id e) rails used by the WCN6855 PMU: keep AON/ANT on. */
&apps_rsc {
	regulators-2 {
		compatible = "qcom,pmr735a-rpmh-regulators";
		qcom,pmic-id = "e";

		vdd-s1-supply = <&vph_pwr>;
		vdd-s2-supply = <&vph_pwr>;
		vdd-s3-supply = <&vph_pwr>;
		vdd-l1-l2-supply = <&pmr735a_s2>;
		vdd-l3-supply = <&pmr735a_s1>;
		vdd-l4-supply = <&pm8350c_s1>;
		vdd-l5-l6-supply = <&pm8350c_s1>;
		vdd-l7-bob-supply = <&vreg_bob>;

		pmr735a_s1: smps1 {
			regulator-name = "pmr735a_s1";
			regulator-min-microvolt = <1200000>;
			regulator-max-microvolt = <1296000>;
		};
		pmr735a_s2: smps2 {
			regulator-name = "pmr735a_s2";
			regulator-min-microvolt = <500000>;
			regulator-max-microvolt = <1040000>;
			regulator-always-on;
		};
		pmr735a_s3: smps3 {
			regulator-name = "pmr735a_s3";
			regulator-min-microvolt = <435000>;
			regulator-max-microvolt = <2352000>;
			regulator-always-on;
		};
		pmr735a_l7: ldo7 {
			regulator-name = "pmr735a_l7";
			regulator-min-microvolt = <2800000>;
			regulator-max-microvolt = <2800000>;
			regulator-always-on;
		};
	};
};

&pcie0 {
	vddpe-3v3-supply = <&wifi_3v3>;
};
'''
open(sys.argv[2], 'w', encoding='utf-8').write(s + extra)
PY
cpp -nostdinc -I "$K/include" -I "$Q" -I "$K/arch/arm64/boot/dts" -undef -D__DTS__ \
	-x assembler-with-cpp -o "/tmp/$OUT.cpp.dts" "/tmp/$OUT.dts"
dtc -q -I dts -O dtb -o "$O/$OUT.dtb" "/tmp/$OUT.cpp.dts"
ls -l "$O/$OUT.dtb"
