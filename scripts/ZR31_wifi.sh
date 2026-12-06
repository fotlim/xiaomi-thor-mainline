#!/bin/bash
# Generate a WiFi experiment DTB for thor PCIe0/WCN6855.
# usage: ZR31_wifi.sh <a0|a|b|bmin> [output-name]
set -euo pipefail
mode="${1:?usage: ZR31_wifi.sh <a0|a|b|bmin> [outname]}"
outname="${2:-thor-wifi-$mode}"
S=$(cd "$(dirname "$0")" && pwd)
K=/mnt/f/thor/work/kernels/linux-6.14
Q=$K/arch/arm64/boot/dts/qcom
O=/mnt/f/thor/work/dts-mainline/out

THOR_BT_ADDR=${THOR_BT_ADDR:-02:e8:fa:bb:ed:5f} bash "$S/ZR20_final.sh" thor-wifi-base >/dev/null
base=/tmp/thor-wifi-base.dts

case "$mode" in
a0)
	extra='/* WiFi A0: only pcie0_phy, remove assigned-clock writes into GCC */
&pcie0_phy {
	status = "okay";
	/delete-property/ assigned-clocks;
	/delete-property/ assigned-clock-rates;
};
'
	;;
a)
	extra='/* WiFi A: only pcie0_phy probe */
&pcie0_phy { status = "okay"; };
'
	;;
b)
	extra='/* WiFi B: PCIe0 controller + SM8475 PHY + WCN6855 */
&pcie0 {
	status = "okay";
	max-link-speed = <2>;
	vdda-supply = <&pm8350_l5>;
};
&pcie0_phy {
	status = "okay";
	compatible = "qcom,sm8475-qmp-gen3x1-pcie-phy";
	vdda-phy-supply = <&pm8350_l5>;
	vdda-pll-supply = <&pm8350c_l10>;
};
'
	;;
bmin)
	extra='/* WiFi B-min: no TLMM perst/pinctrl dependency */
&pcie0 {
	status = "okay";
	max-link-speed = <2>;
	vdda-supply = <&pm8350_l5>;
	/delete-property/ perst-gpios;
	/delete-property/ wake-gpios;
	/delete-property/ pinctrl-0;
	/delete-property/ pinctrl-names;
};
&pcie0_phy {
	status = "okay";
	compatible = "qcom,sm8475-qmp-gen3x1-pcie-phy";
	vdda-phy-supply = <&pm8350_l5>;
	vdda-pll-supply = <&pm8350c_l10>;
};
'
	;;
*)
	echo "unknown mode: $mode" >&2
	exit 2
	;;
esac

python3 - "$base" "/tmp/$outname.dts" "$extra" <<'PY'
import sys
src, dst, extra = sys.argv[1], sys.argv[2], sys.argv[3]
s = open(src, encoding='utf-8').read()
open(dst, 'w', encoding='utf-8').write(s + extra)
PY
cpp -nostdinc -I "$K/include" -I "$Q" -I "$K/arch/arm64/boot/dts" -undef -D__DTS__ \
	-x assembler-with-cpp -o "/tmp/$outname.cpp.dts" "/tmp/$outname.dts"
dtc -q -I dts -O dtb -o "$O/$outname.dtb" "/tmp/$outname.cpp.dts"
ls -l "$O/$outname.dtb"
