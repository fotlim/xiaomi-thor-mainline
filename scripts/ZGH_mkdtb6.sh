#!/bin/bash
# ZGH_mkdtb6.sh: 720x25/2片/bpc10 + thor,framedma [shift] [+ cmdtrig]
# 用法: ZGH_mkdtb6.sh <shift> <out.dtb> [cmdtrig:0/1]
set -o pipefail
K=/mnt/f/thor/work/kernels/linux-6.14
Q=$K/arch/arm64/boot/dts/qcom
O=/mnt/f/thor/work/dts-mainline/out
SHIFT=${1:-0}; OUT=${2:-thor-fd0.dtb}; CT=${3:-1}

python3 - "$SHIFT" "$CT" <<'PY'
import sys
shift, ct = sys.argv[1], sys.argv[2]
dsi = f"\tthor,framedma;\n\tthor,framedma-shift = <{shift}>;\n"
if ct == '1':
    dsi += "\tthor,cmdtrig-src = <4>;\n\tthor,cmdtrig-wc = <2>;\n"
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
{dsi}
	panel@0 {{
		compatible = "xiaomi,l1-38-0c-0a";
		reg = <0>;
		vci-supply = <&panel_vci>;
		vddio-supply = <&panel_vddio>;
		vddd-supply = <&panel_vddd>;
		thor,slice-width = <720>;
		thor,slice-height = <25>;
		thor,slice-count = <2>;
		thor,bpc = <10>;
		port {{ panel_in: endpoint {{ remote-endpoint = <&mdss_dsi0_out>; }}; }};
	}};
}};

&mdss_dsi0_phy {{ status = "okay"; }};
"""
open('/tmp/thor_fd.dts', 'w', encoding='utf-8').write(s + extra)
print('ok: framedma shift', shift, 'cmdtrig', ct)
PY

cpp -nostdinc -I "$K/include" -I "$Q" -I "$K/arch/arm64/boot/dts" \
	-undef -D__DTS__ -x assembler-with-cpp -o /tmp/thor_fd.cpp.dts /tmp/thor_fd.dts 2>&1 | head -3
dtc -q -I dts -O dtb -o "$O/$OUT" /tmp/thor_fd.cpp.dts 2>&1 | head -3
ls -l "$O/$OUT"
