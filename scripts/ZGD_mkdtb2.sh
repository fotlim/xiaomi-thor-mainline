#!/bin/bash
# ZGD_mkdtb2.sh: 造带 DSC 几何 + cmd-DMA 寄存器开关的 panel DTB
# 用法: ZGD_mkdtb2.sh <sw> <sh> <count> <bpc> <src|-> <wc|-> <fire|0/1> <out>
set -o pipefail
K=/mnt/f/thor/work/kernels/linux-6.14
Q=$K/arch/arm64/boot/dts/qcom
O=/mnt/f/thor/work/dts-mainline/out
SW=${1:-720}; SH=${2:-25}; SC=${3:-2}; BPC=${4:-10}
SRC=${5:--}; WC=${6:--}; FIRE=${7:-0}; OUT=${8:-thor-tune.dtb}; DSCM=${9:--}

python3 - "$SW" "$SH" "$SC" "$BPC" "$SRC" "$WC" "$FIRE" "$DSCM" <<'PY'
import sys
sw, sh, sc, bpc, src, wc, fire, dscm = sys.argv[1:9]

dsi_extra = ""
if src != '-':
    dsi_extra += f"\t\tthor,cmdtrig-src = <{src}>;\n"
if wc != '-':
    dsi_extra += f"\t\tthor,cmdtrig-wc = <{wc}>;\n"
if fire not in ('0', '-', ''):
    dsi_extra += "\t\tthor,cmdtrig-fire = <1>;\n"
if dscm != '-':
    dsi_extra += f"\t\tthor,dsc-mode = <{dscm}>;\n"

src_dts = '/mnt/f/thor/work/dts-mainline/out/sm8475-xiaomi-thor.dts'
s = open(src_dts, encoding='utf-8').read()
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
{dsi_extra}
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
open('/tmp/thor_tune2.dts', 'w', encoding='utf-8').write(s + extra)
print(f'ok: slice={sw}x{sh} count={sc} bpc={bpc} src={src} wc={wc} fire={fire}')
PY

cpp -nostdinc -I "$K/include" -I "$Q" -I "$K/arch/arm64/boot/dts" \
	-undef -D__DTS__ -x assembler-with-cpp -o /tmp/thor_tune2.cpp.dts /tmp/thor_tune2.dts 2>&1 | head -3
dtc -q -I dts -O dtb -o "$O/$OUT" /tmp/thor_tune2.cpp.dts 2>&1 | head -3
ls -l "$O/$OUT"
