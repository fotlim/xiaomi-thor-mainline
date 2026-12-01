#!/bin/bash
# ZEY: 造 no-DSC 测试用的 DTB（panel compatible 改成 -nodsc）+ 打包镜像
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

&mdss_dsi0_out {
	remote-endpoint = <&panel_in>;
	data-lanes = <3 0 1 2>;
};

&mdss_dsi0 {
	status = "okay";

	panel@0 {
		compatible = "xiaomi,l1-38-0c-0a-nodsc";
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
open('/tmp/thor_panel7.dts', 'w', encoding='utf-8').write(s + extra)
print('ok: panel7 (nodsc) dts')
PY

cpp -nostdinc -I "$K/include" -I "$Q" -I "$K/arch/arm64/boot/dts" \
	-undef -D__DTS__ -x assembler-with-cpp -o /tmp/thor_panel7.cpp.dts /tmp/thor_panel7.dts 2>&1 | head -5
dtc -q -I dts -O dtb -o "$O/thor-panel7.dtb" /tmp/thor_panel7.cpp.dts 2>&1 | head -5
ls -l "$O/thor-panel7.dtb" || exit 1

IMG=${1:-Image-thor-614nodsc}
if [ ! -f "$O/boot/$IMG" ]; then
	echo "还没有 $O/boot/$IMG"
	exit 1
fi
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/$IMG" "$S/init_p178.c" 3600 \
	"$O/thor-panel7.dtb" "$O/boot/thor-nodsc.img" >/dev/null 2>&1
ls -l "$O/boot/thor-nodsc.img"
echo built