#!/bin/bash
# ZEA: 造一个 panel@0 **不带 supply** 的 DTB（验证"regulator 设备链接把 panel 探针卡住"这个假设）
#      同时打镜像。整条链路自己生成，不依赖 /tmp 旧文件。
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

&mdss_dsi0 {
	status = "okay";

	panel@0 {
		compatible = "xiaomi,l1-38-0c-0a";
		reg = <0>;
	};
};

&mdss_dsi0_phy { status = "okay"; };
'''
open('/tmp/thor_panel_nosup.dts', 'w', encoding='utf-8').write(s + extra)
print('ok: panel@0 不带 supply')
PY

cpp -nostdinc -I "$K/include" -I "$Q" -I "$K/arch/arm64/boot/dts" \
	-undef -D__DTS__ -x assembler-with-cpp -o /tmp/thor_panel_nosup.cpp.dts /tmp/thor_panel_nosup.dts 2>&1 | head -5
dtc -q -I dts -O dtb -o "$O/thor-panel3.dtb" /tmp/thor_panel_nosup.cpp.dts 2>&1 | head -5
ls -l "$O/thor-panel3.dtb" || exit 1

BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614dsp2" "$S/init_p170.c" 900 \
	"$O/thor-panel3.dtb" "$O/boot/thor-panel3.img" >/dev/null 2>&1
ls -l "$O/boot/thor-panel3.img"
echo built