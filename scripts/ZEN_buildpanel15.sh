#!/bin/bash
# ZEN: 在 DSI 的 port@1 endpoint 上补 data-lanes = <3 0 1 2>（vendor 的 lane_map_3012）
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
K=/mnt/f/thor/work/kernels/linux-6.14
Q=$K/arch/arm64/boot/dts/qcom

python3 - <<'PY'
src = '/mnt/f/thor/work/dts-mainline/out/sm8475-xiaomi-thor.dts'
s = open(src, encoding='utf-8').read()
extra = '''
/ {
	panel_vci: regulator-panel-vci {
		compatible = "regulator-fixed";
		regulator-name = "panel-vci";
		regulator-min-microvolt = <3000000>;
		regulator-max-microvolt = <3000000>;
		regulator-boot-on;
		regulator-always-on;
	};
	panel_vddio: regulator-panel-vddio {
		compatible = "regulator-fixed";
		regulator-name = "panel-vddio";
		regulator-min-microvolt = <1800000>;
		regulator-max-microvolt = <1800000>;
		regulator-boot-on;
		regulator-always-on;
	};
	panel_vddd: regulator-panel-vddd {
		compatible = "regulator-fixed";
		regulator-name = "panel-vddd";
		regulator-min-microvolt = <1500000>;
		regulator-max-microvolt = <1500000>;
		regulator-boot-on;
		regulator-always-on;
	};
};

&mdss { status = "okay"; };

/* 关键：lane 顺序按 vendor 的 lane_map_3012 = <3 0 1 2>（主线支持的 8 种之一）*/
&mdss_dsi0_out {
	remote-endpoint = <&panel_in>;
	data-lanes = <3 0 1 2>;
};

&mdss_dsi0 {
	status = "okay";

	panel@0 {
		compatible = "xiaomi,l1-38-0c-0a";
		reg = <0>;

		vci-supply = <&panel_vci>;
		vddio-supply = <&panel_vddio>;
		vddd-supply = <&panel_vddd>;

		port {
			panel_in: endpoint {
				remote-endpoint = <&mdss_dsi0_out>;
			};
		};
	};
};

&mdss_dsi0_phy { status = "okay"; };
'''
open('/tmp/thor_panel5.dts', 'w', encoding='utf-8').write(s + extra)
print('ok: 加了 data-lanes = <3 0 1 2>')
PY

cpp -nostdinc -I "$K/include" -I "$Q" -I "$K/arch/arm64/boot/dts" \
	-undef -D__DTS__ -x assembler-with-cpp -o /tmp/thor_panel5.cpp.dts /tmp/thor_panel5.dts 2>&1 | head -5
dtc -q -I dts -O dtb -o "$O/thor-panel5.dtb" /tmp/thor_panel5.cpp.dts 2>&1 | head -5
ls -l "$O/thor-panel5.dtb" || exit 1

BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614dsp9" "$S/init_p173.c" 3600 \
	"$O/thor-panel5.dtb" "$O/boot/thor-panel15.img" >/dev/null 2>&1
ls -l "$O/boot/thor-panel15.img"
echo built