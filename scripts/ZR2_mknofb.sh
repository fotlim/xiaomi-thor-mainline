#!/bin/bash
set -o pipefail
K=/mnt/f/thor/work/kernels/linux-6.14
Q=$K/arch/arm64/boot/dts/qcom
O=/mnt/f/thor/work/dts-mainline/out
python3 - <<"PY"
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
    status="okay";
    thor,no-from-fb;
    panel@0 { compatible="xiaomi,l1-38-0c-0a"; reg=<0>; vci-supply=<&panel_vci>; vddio-supply=<&panel_vddio>; vddd-supply=<&panel_vddd>; };
};
&mdss_dsi0_phy { status="okay"; };
"""
open("/tmp/thor_panel_nofb.dts","w",encoding="utf-8").write(s+extra)
print("wrote /tmp/thor_panel_nofb.dts")
PY
cpp -nostdinc -I "$K/include" -I "$Q" -I "$K/arch/arm64/boot/dts" -undef -D__DTS__ -x assembler-with-cpp -o /tmp/thor_panel_nofb.cpp.dts /tmp/thor_panel_nofb.dts 2>&1 | head
dtc -q -I dts -O dtb -o "$O/thor-panel-nofb.dtb" /tmp/thor_panel_nofb.cpp.dts 2>&1 | head
ls -l "$O/thor-panel-nofb.dtb"
echo "=== check thor,no-from-fb ==="
dtc -I dtb -O dts "$O/thor-panel-nofb.dtb" 2>/dev/null | grep -B1 -A1 "no-from-fb"
