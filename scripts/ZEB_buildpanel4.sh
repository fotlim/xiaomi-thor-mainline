#!/bin/bash
# ZEB: 面板接上 DSI 的 port@1 endpoint（主线 msm 的 dsi_bind 要求 port@1 有 next bridge）
#      devm_drm_of_get_bridge(dsi_node, 1, 0) → 顺着 remote-endpoint 找到 panel 节点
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

/* DSI 的 port@1 endpoint 指向面板 → dsi_bind 里的 devm_drm_of_get_bridge 才能拿到 next bridge */
&mdss_dsi0_out {
	remote-endpoint = <&panel_in>;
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
open('/tmp/thor_panel4.dts', 'w', encoding='utf-8').write(s + extra)
print('ok: panel@0 + port/endpoint 接到 dsi port@1')
PY

cpp -nostdinc -I "$K/include" -I "$Q" -I "$K/arch/arm64/boot/dts" \
	-undef -D__DTS__ -x assembler-with-cpp -o /tmp/thor_panel4.cpp.dts /tmp/thor_panel4.dts 2>&1 | head -5
dtc -q -I dts -O dtb -o "$O/thor-panel4.dtb" /tmp/thor_panel4.cpp.dts 2>&1 | head -5
ls -l "$O/thor-panel4.dtb" || exit 1
echo "=== 确认 endpoint 连线 ==="
dtc -I dtb -O dts "$O/thor-panel4.dtb" 2>/dev/null | grep -B2 -A3 'panel_in\|remote-endpoint' | head -24

BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614dsp2" "$S/init_p170.c" 900 \
	"$O/thor-panel4.dtb" "$O/boot/thor-panel4.img" >/dev/null 2>&1
ls -l "$O/boot/thor-panel4.img"
echo built