#!/bin/bash
# ZGA_mkdtb.sh: 造带 thor,* DSC 参数的 panel DTB
# 用法: ZGA_mkdtb.sh <slice_w> <slice_h> <slice_count> <bpc> <out_dtb>
set -o pipefail
K=/mnt/f/thor/work/kernels/linux-6.14
Q=$K/arch/arm64/boot/dts/qcom
O=/mnt/f/thor/work/dts-mainline/out
SW=${1:-720}; SH=${2:-25}; SC=${3:-2}; BPC=${4:-8}; OUT=${5:-thor-tune.dtb}

python3 - "$SW" "$SH" "$SC" "$BPC" <<'PY'
import sys
sw, sh, sc, bpc = sys.argv[1:5]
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
		compatible = "xiaomi,l1-38-0c-0a";
		reg = <0>;
		vci-supply = <&panel_vci>;
		vddio-supply = <&panel_vddio>;
		vddd-supply = <&panel_vddd>;
		thor,slice-width = <{sw}>;
		thor,slice-height = <{sh}>;
		thor,slice-count = <{sc}>;
		thor,bpc = <{bpc}>;
		port {{ panel_in: endpoint {{ remote-endpoint = <&mdss_dsi0_out>; }}; }};
	}};
}};

&mdss_dsi0_phy {{ status = "okay"; }};
"""
open('/tmp/thor_tune.dts', 'w', encoding='utf-8').write(s + extra)
print(f'ok: slice={sw}x{sh} count={sc} bpc={bpc}')
PY

cpp -nostdinc -I "$K/include" -I "$Q" -I "$K/arch/arm64/boot/dts" \
	-undef -D__DTS__ -x assembler-with-cpp -o /tmp/thor_tune.cpp.dts /tmp/thor_tune.dts 2>&1 | head -3
dtc -q -I dts -O dtb -o "$O/$OUT" /tmp/thor_tune.cpp.dts 2>&1 | head -3
ls -l "$O/$OUT"
