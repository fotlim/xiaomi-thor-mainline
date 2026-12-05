#!/bin/bash
# ZR9: build a panel DTB variant with a given MDP trigger source value.
# 用法: ZR9_panel_mt.sh <mdp_trigger>   (0=NONE 2=TE 4=SW 5=SW_SEOF 6=SW_TE)
# 产出: out/thor-panel-mt<N>.dtb （nofb + spp2 + bpc10 + slice25 + mdp-trigger=N）
set -o pipefail
MT="${1:-2}"
K=/mnt/f/thor/work/kernels/linux-6.14
Q=$K/arch/arm64/boot/dts/qcom
O=/mnt/f/thor/work/dts-mainline/out
OUT="thor-panel-mt${MT}"
python3 - "$MT" "$OUT" <<"PY"
import sys
mt, out = sys.argv[1], sys.argv[2]
src="/mnt/f/thor/work/dts-mainline/out/sm8475-xiaomi-thor.dts"
s=open(src,encoding="utf-8").read()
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
  panel@0 { compatible="xiaomi,l1-38-0c-0a"; reg=<0>; vci-supply=<&panel_vci>; vddio-supply=<&panel_vddio>; vddd-supply=<&panel_vddd>; thor,bpc=<10>; port { panel_in: endpoint { remote-endpoint=<&mdss_dsi0_out>; }; }; };
};
&mdss_dsi0_out { remote-endpoint = <&panel_in>; };
&mdss_dsi0_phy { status="okay"; };
""".replace("MTVAL", mt)
open("/tmp/%s.dts"%out,"w",encoding="utf-8").write(s+extra)
print("wrote /tmp/%s.dts"%out)
PY
cpp -nostdinc -I "$K/include" -I "$Q" -I "$K/arch/arm64/boot/dts" -undef -D__DTS__ -x assembler-with-cpp -o /tmp/$OUT.cpp.dts /tmp/$OUT.dts 2>&1 | head -3
dtc -q -I dts -O dtb -o "$O/$OUT.dtb" /tmp/$OUT.cpp.dts 2>&1 | head -3
ls -l "$O/$OUT.dtb"
dtc -I dtb -O dts "$O/$OUT.dtb" 2>/dev/null | grep -E 'thor,mdp-trigger|no-from-fb|slice-per-pkt|thor,bpc'
