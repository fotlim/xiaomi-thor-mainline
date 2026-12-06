#!/bin/bash
# ZR8: build a panel DTB variant with thor,slice-height=50 (vendor value) +
#      no-from-fb + spp2 + bpc10 + correct OF graph. For A/B vs default sh=25.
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
    status = "okay";
    thor,no-from-fb;
    thor,slice-per-pkt = <2>;
    panel@0 {
        compatible = "xiaomi,l1-38-0c-0a";
        reg = <0>;
        vci-supply = <&panel_vci>;
        vddio-supply = <&panel_vddio>;
        vddd-supply = <&panel_vddd>;
        thor,bpc = <10>;
        thor,slice-height = <50>;
        port { panel_in: endpoint { remote-endpoint = <&mdss_dsi0_out>; }; };
    };
};
&mdss_dsi0_out { remote-endpoint = <&panel_in>; };
&mdss_dsi0_phy { status="okay"; };
"""
open("/tmp/thor-panel-nofb-sh50.dts","w",encoding="utf-8").write(s+extra)
print("wrote /tmp/thor-panel-nofb-sh50.dts")
PY
cpp -nostdinc -I "$K/include" -I "$Q" -I "$K/arch/arm64/boot/dts" -undef -D__DTS__ -x assembler-with-cpp -o /tmp/thor-panel-nofb-sh50.cpp.dts /tmp/thor-panel-nofb-sh50.dts 2>&1 | head
dtc -q -I dts -O dtb -o "$O/thor-panel-nofb-sh50.dtb" /tmp/thor-panel-nofb-sh50.cpp.dts 2>&1 | head
ls -l "$O/thor-panel-nofb-sh50.dtb"
echo "=== verify slice-height + spp ==="
dtc -I dtb -O dts "$O/thor-panel-nofb-sh50.dtb" 2>/dev/null | grep -E 'thor,bpc|thor,slice-height|slice-per-pkt|no-from-fb'
