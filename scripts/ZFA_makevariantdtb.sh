#!/bin/bash
# ZFA: 造 v3 的 DTB（compatible = xiaomi,l1-38-0c-0a-v3）
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
K=/mnt/f/thor/work/kernels/linux-6.14
Q=$K/arch/arm64/boot/dts/qcom
COMPAT=${1:-xiaomi,l1-38-0c-0a-v3}
OUTDTB=${2:-thor-panel8.dtb}

python3 - "$COMPAT" "$OUTDTB" <<'PY'
import sys
compat, outdtb = sys.argv[1], sys.argv[2]
src = '/mnt/f/thor/work/dts-mainline/out/sm8475-xiaomi-thor.dts'
s = open(src, encoding='utf-8').read()
extra = f"""
/ {{
	panel_vci: regulator-panel-vci {{ compatible = "regulator-fixed"; regulator-name = "panel-vci";
		regulator-min-microvolt = <3000000>; regulator-max-microvolt = <3000000>;
		regulator-boot-on; regulator-always-on; }};
	panel_vddio: regulator-panel-vddio {{ compatible = "regulator-fixed"; regulator-name = "panel-vddio";
		regulator-min-microvolt = <1800000>; regulator-max-microvolt = <1800000>;
		regulator-boot-on; regulator-always-on; }};
	panel_vddd: regulator-panel-vddd {{ compatible = "regulator-fixed"; regulator-name = "panel-vddd";
		regulator-min-microvolt = <1500000>; regulator-max-microvolt = <1500000>;
		regulator-boot-on; regulator-always-on; }};
}};

&mdss {{ status = "okay"; }};

&mdss_dsi0_out {{
	remote-endpoint = <&panel_in>;
	data-lanes = <0 1 2 3>;
}};

&mdss_dsi0 {{
	status = "okay";
	panel@0 {{
		compatible = "{compat}";
		reg = <0>;
		vci-supply = <&panel_vci>;
		vddio-supply = <&panel_vddio>;
		vddd-supply = <&panel_vddd>;
		port {{ panel_in: endpoint {{ remote-endpoint = <&mdss_dsi0_out>; }}; }};
	}};
}};

&mdss_dsi0_phy {{ status = "okay"; }};
"""
open('/tmp/thor_v3.dts', 'w', encoding='utf-8').write(s + extra)
print('ok:', compat, outdtb)
PY

cpp -nostdinc -I "$K/include" -I "$Q" -I "$K/arch/arm64/boot/dts" \
	-undef -D__DTS__ -x assembler-with-cpp -o /tmp/thor_v3.cpp.dts /tmp/thor_v3.dts 2>&1 | head -3
dtc -q -I dts -O dtb -o "$O/$OUTDTB" /tmp/thor_v3.cpp.dts 2>&1 | head -3
ls -l "$O/$OUTDTB"