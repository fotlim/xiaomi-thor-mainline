#!/bin/bash
# ZR10: parametrized panel DTB: <mt> [dscmode] [slice_height]
#   mt = MDP trigger (0/2/4/5/6); dscmode = override dsc_common_mode (hex via dtc <0x..>);
#   slice_height = override (default keep 25)
set -o pipefail
MT="${1:-2}"; DM="${2:-}"; SH="${3:-}"
K=/mnt/f/thor/work/kernels/linux-6.14
Q=$K/arch/arm64/boot/dts/qcom
O=/mnt/f/thor/work/dts-mainline/out
OUT="thor-panel-mt${MT}${DM:+-dm${DM}}${SH:+-sh${SH}}"
python3 - "$MT" "$DM" "$SH" "$OUT" <<"PY"
import sys
mt, dm, sh, out = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4]
src="/mnt/f/thor/work/dts-mainline/out/sm8475-xiaomi-thor.dts"
s=open(src,encoding="utf-8").read()
dscline = ("  thor,dsc-mode = <%s>;\n" % dm) if dm else ""
shline = ("        thor,slice-height = <%s>;\n" % sh) if sh else ""
extra="""
/ {
  panel_vci: regulator-panel-vci { compatible="regulator-fixed"; regulator-name="panel-vci"; regulator-min-microvolt=<3000000>; regulator-max-microvolt=<3000000>; regulator-boot-on; regulator-always-on; };
  panel_vddio: regulator-panel-vddio { compatible="regulator-fixed"; regulator-name="panel-vddio"; regulator-min-microvolt=<1800000>; regulator-max-microvolt=<1800000>; regulator-boot-on; regulator-always-on; };
  panel_vddd: regulator-panel-vddd { compatible="regulator-fixed"; regulator-name="panel-vddd"; regulator-min-microvolt=<1500000>; regulator-max-microvolt=<1500000>; regulator-boot-on; regulator-always-on; };
};
&mdss { status="okay"; };
&mdss_dsi0 {
  status = "okay";
  thor,no-from-fb;
  thor,slice-per-pkt = <2>;
  thor,mdp-trigger = <MTVAL>;
DSCLINE
  panel@0 { compatible="xiaomi,l1-38-0c-0a"; reg=<0>; vci-supply=<&panel_vci>; vddio-supply=<&panel_vddio>; vddd-supply=<&panel_vddd>; thor,bpc=<10>;
SHLINE
    port { panel_in: endpoint { remote-endpoint=<&mdss_dsi0_out>; }; }; };
};
&mdss_dsi0_out { remote-endpoint = <&panel_in>; };
&mdss_dsi0_phy { status="okay"; };
""".replace("MTVAL", mt).replace("DSCLINE", dscline).replace("SHLINE", shline)
open("/tmp/%s.dts"%out,"w",encoding="utf-8").write(s+extra)
print("wrote /tmp/%s.dts"%out)
PY
cpp -nostdinc -I "$K/include" -I "$Q" -I "$K/arch/arm64/boot/dts" -undef -D__DTS__ -x assembler-with-cpp -o /tmp/$OUT.cpp.dts /tmp/$OUT.dts 2>&1 | head -3
dtc -q -I dts -O dtb -o "$O/$OUT.dtb" /tmp/$OUT.cpp.dts 2>&1 | head -3
ls -l "$O/$OUT.dtb"
dtc -I dtb -O dts "$O/$OUT.dtb" 2>/dev/null | grep -E 'thor,mdp-trigger|thor,dsc-mode|slice-height|slice-per-pkt|thor,bpc'
