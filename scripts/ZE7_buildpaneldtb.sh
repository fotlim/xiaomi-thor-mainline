#!/bin/bash
# ZE7: 造一个带 panel 的测试 DTB（交付 DTS + 面板节点 + 三个 regulator）
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
K=/mnt/f/thor/work/kernels/linux-6.14
Q=$K/arch/arm64/boot/dts/qcom

python3 - <<'PY'
src = '/mnt/f/thor/work/dts-mainline/out/sm8475-xiaomi-thor.dts'
dst = '/tmp/thor_panel.dts'
s = open(src, encoding='utf-8').read()
extra = '''
/*
 * ===== 显示（第一步：点亮面板）=====
 *
 * 面板三个电源的使能脚在 tlmm（gpio75/74/64），主线拿不到 tlmm，
 * 所以这里当作"bootloader 已经打开"的固定 regulator：boot-on + always-on。
 */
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

&mdss {
	status = "okay";
};

&mdss_dsi0 {
	status = "okay";

	panel@0 {
		compatible = "xiaomi,l1-38-0c-0a";
		reg = <0>;

		vci-supply = <&panel_vci>;
		vddio-supply = <&panel_vddio>;
		vddd-supply = <&panel_vddd>;
	};
};

&mdss_dsi0_phy {
	status = "okay";
};
'''
open(dst, 'w', encoding='utf-8').write(s + extra)
print('ok: 加了 panel@0 + 三个 panel regulator')
PY

cpp -nostdinc -I "$K/include" -I "$Q" -I "$K/arch/arm64/boot/dts" \
	-undef -D__DTS__ -x assembler-with-cpp -o /tmp/thor_panel.cpp.dts /tmp/thor_panel.dts 2>&1 | head -10
dtc -q -I dts -O dtb -o "$O/thor-panel.dtb" /tmp/thor_panel.cpp.dts 2>&1 | head -10
ls -l "$O/thor-panel.dtb"
echo "=== 确认面板节点 ==="
dtc -I dtb -O dts "$O/thor-panel.dtb" 2>/dev/null | grep -A6 'panel@0 {' | head -12