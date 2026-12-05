#!/bin/bash
# ZR3: 造带正确 OF-graph 端口连接的面板 DTB（修复 dsi_bind 的 -19/ENODEV）
#   - DSI port@0 -> dpu_intf1_out 已在 sm8450.dtsi
#   - 这里补 port@1(mdss_dsi0_out) <-> panel_in 的连接
set -o pipefail
K=/mnt/f/thor/work/kernels/linux-6.14
Q=$K/arch/arm64/boot/dts/qcom
O=/mnt/f/thor/work/dts-mainline/out

gen() {
  local outname="$1"; local knobs="$2"
  python3 - "$outname" "$knobs" <<"PY"
import sys
outname, knobs = sys.argv[1], sys.argv[2]
src="/mnt/f/thor/work/dts-mainline/out/sm8475-xiaomi-thor.dts"
s=open(src,encoding="utf-8").read()
extra = """
/ {
    panel_vci: regulator-panel-vci { compatible="regulator-fixed"; regulator-name="panel-vci"; regulator-min-microvolt=<3000000>; regulator-max-microvolt=<3000000>; regulator-boot-on; regulator-always-on; };
    panel_vddio: regulator-panel-vddio { compatible="regulator-fixed"; regulator-name="panel-vddio"; regulator-min-microvolt=<1800000>; regulator-max-microvolt=<1800000>; regulator-boot-on; regulator-always-on; };
    panel_vddd: regulator-panel-vddd { compatible="regulator-fixed"; regulator-name="panel-vddd"; regulator-min-microvolt=<1500000>; regulator-max-microvolt=<1500000>; regulator-boot-on; regulator-always-on; };
};
&mdss { status="okay"; };
&mdss_dsi0 {
    status = "okay";
    thor,slice-per-pkt = <2>;
    KNOBS_HERE
    panel@0 {
        compatible = "xiaomi,l1-38-0c-0a";
        reg = <0>;
        vci-supply = <&panel_vci>;
        vddio-supply = <&panel_vddio>;
        vddd-supply = <&panel_vddd>;
        thor,bpc = <10>;
        port {
            panel_in: endpoint {
                remote-endpoint = <&mdss_dsi0_out>;
            };
        };
    };
};
&mdss_dsi0_out {
    remote-endpoint = <&panel_in>;
};
&mdss_dsi0_phy { status="okay"; };
""".replace("KNOBS_HERE", knobs)
open("/tmp/%s.dts"%outname,"w",encoding="utf-8").write(s+extra)
print("wrote /tmp/%s.dts"%outname)
PY
  cpp -nostdinc -I "$K/include" -I "$Q" -I "$K/arch/arm64/boot/dts" -undef -D__DTS__ -x assembler-with-cpp -o /tmp/$outname.cpp.dts /tmp/$outname.dts 2>&1 | head -5
  dtc -q -I dts -O dtb -o "$O/$outname.dtb" /tmp/$outname.cpp.dts 2>&1 | head -5
  ls -l "$O/$outname.dtb"
}

gen "thor-panel"      ""
gen "thor-panel-nofb" "thor,no-from-fb;"

echo "=== verify graph in thor-panel.dtb ==="
dtc -I dtb -O dts "$O/thor-panel.dtb" 2>/dev/null | grep -A20 'dsi@ae94000 {' | grep -E 'port@|endpoint|remote-endpoint|panel@|panel_in|mdss_dsi0_out' | head -20
echo "=== verify panel_in present ==="
dtc -I dtb -O dts "$O/thor-panel.dtb" 2>/dev/null | grep -A3 'panel_in'
