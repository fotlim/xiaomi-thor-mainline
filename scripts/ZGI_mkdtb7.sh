#!/bin/bash
# ZGI_mkdtb7.sh: 720x25/2片/bpc10 + 可选 framedma / no-from-fb / cmdtrig
# 用法: ZGI_mkdtb7.sh <mode> <out.dtb> [shift]
#   mode bit0 = framedma, bit1 = no-from-fb, bit2 = cmdtrig(src=4,wc=2)
set -o pipefail
K=/mnt/f/thor/work/kernels/linux-6.14
Q=$K/arch/arm64/boot/dts/qcom
O=/mnt/f/thor/work/dts-mainline/out
MODE=${1:-0}; OUT=${2:-thor-g0.dtb}; SHIFT=${3:-0}

python3 - "$MODE" "$SHIFT" <<'PY'
import sys
mode = int(sys.argv[1]); shift = sys.argv[2]
dsi = ""
if mode & 1:
    dsi += f"\tthor,framedma;\n\tthor,framedma-shift = <{shift}>;\n"
if mode & 2:
    dsi += "\tthor,no-from-fb;\n"
if mode & 4:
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
open('/tmp/thor_g.dts', 'w', encoding='utf-8').write(s + extra)
print('ok: mode', mode, 'shift', shift)
PY

cpp -nostdinc -I "$K/include" -I "$Q" -I "$K/arch/arm64/boot/dts" \
	-undef -D__DTS__ -x assembler-with-cpp -o /tmp/thor_g.cpp.dts /tmp/thor_g.dts 2>&1 | head -3
dtc -q -I dts -O dtb -o "$O/$OUT" /tmp/thor_g.cpp.dts 2>&1 | head -3
ls -l "$O/$OUT"