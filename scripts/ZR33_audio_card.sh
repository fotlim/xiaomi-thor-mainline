#!/bin/bash
# Build the thor audio-card DTB: WCD9385 (SoundWire) + 2x CS35L41 (I2C/TDM)
# + qcom,sm8450-sndcard.  Keeps the verified BT/touch/display base intact.
set -euo pipefail
S=$(cd "$(dirname "$0")" && pwd)
K=/mnt/f/thor/work/kernels/linux-6.14
Q=$K/arch/arm64/boot/dts/qcom
O=/mnt/f/thor/work/dts-mainline/out
OUT="${1:-thor-audio-card}"

THOR_BT_ADDR=${THOR_BT_ADDR:-02:e8:fa:bb:ed:5f} bash "$S/ZR20_final.sh" audio-card-base >/dev/null
python3 - /tmp/audio-card-base.dts "/tmp/$OUT.dts" <<'PY'
import sys
s = open(sys.argv[1], encoding='utf-8').read()
extra = r'''
/* ================= thor audio card ================= */
/ {
	wcd938x: audio-codec {
		compatible = "qcom,wcd9385-codec";
		pinctrl-names = "default";
		pinctrl-0 = <&wcd_default>;

		qcom,micbias1-microvolt = <2750000>;
		qcom,micbias2-microvolt = <2750000>;
		qcom,micbias3-microvolt = <2750000>;
		qcom,micbias4-microvolt = <2750000>;
		qcom,mbhc-buttons-vthreshold-microvolt =
			<75000 150000 237000 500000 500000 500000 500000 500000>;
		qcom,mbhc-headset-vthreshold-microvolt = <1700000>;
		qcom,mbhc-headphone-vthreshold-microvolt = <50000>;
		qcom,rx-device = <&wcd_rx>;
		qcom,tx-device = <&wcd_tx>;

		reset-gpios = <&tlmm 43 GPIO_ACTIVE_LOW>;

		vdd-buck-supply = <&pm8350_s10>;
		vdd-rxtx-supply = <&pm8350_s10>;
		vdd-io-supply = <&pm8350_s10>;
		vdd-mic-bias-supply = <&vreg_bob>;

		#sound-dai-cells = <1>;
	};
};

&tlmm {
	wcd_default: wcd-reset-n-active-state {
		pins = "gpio43";
		function = "gpio";
		drive-strength = <16>;
		bias-disable;
		output-low;
	};

	cs35l41_b_reset: cs35l41-b-reset {
		pins = "gpio24";
		function = "gpio";
		drive-strength = <16>;
		bias-disable;
		output-high;
	};

	cs35l41_b_irq: cs35l41-b-irq {
		pins = "gpio63";
		function = "gpio";
		drive-strength = <2>;
		bias-pull-up;
	};

	cs35l41_t_reset: cs35l41-t-reset {
		pins = "gpio66";
		function = "gpio";
		drive-strength = <16>;
		bias-disable;
		output-high;
	};

	cs35l41_t_irq: cs35l41-t-irq {
		pins = "gpio88";
		function = "gpio";
		drive-strength = <2>;
		bias-pull-up;
	};
};

&i2c15 {
	clock-frequency = <100000>;
	status = "okay";

	cs35l41_b: speaker-amp@42 {
		compatible = "cirrus,cs35l41";
		reg = <0x42>;
		interrupt-parent = <&tlmm>;
		interrupts = <63 0x2008>;
		pinctrl-names = "default";
		pinctrl-0 = <&cs35l41_b_reset &cs35l41_b_irq>;
		reset-gpios = <&tlmm 24 GPIO_ACTIVE_HIGH>;
		VA-supply = <&pm8350c_l2>;
		VP-supply = <&pm8350c_l9>;
		cirrus,boost-peak-milliamp = <4000>;
		cirrus,boost-ind-nanohenry = <1000>;
		cirrus,boost-cap-microfarad = <15>;
		cirrus,gpio2-src-select = <4>;
		cirrus,gpio2-output-high;
		cirrus,asp-sdout-hiz = <3>;
		cirrus,right-channel-amp;
		sound-name-prefix = "SpkrRight";
		#sound-dai-cells = <1>;
	};

	cs35l41_t: speaker-amp@43 {
		compatible = "cirrus,cs35l41";
		reg = <0x43>;
		interrupt-parent = <&tlmm>;
		interrupts = <88 0x2008>;
		pinctrl-names = "default";
		pinctrl-0 = <&cs35l41_t_reset &cs35l41_t_irq>;
		reset-gpios = <&tlmm 66 GPIO_ACTIVE_HIGH>;
		VA-supply = <&pm8350c_l2>;
		VP-supply = <&pm8350c_l9>;
		cirrus,boost-peak-milliamp = <4000>;
		cirrus,boost-ind-nanohenry = <1000>;
		cirrus,boost-cap-microfarad = <15>;
		cirrus,gpio2-src-select = <4>;
		cirrus,gpio2-output-high;
		cirrus,asp-sdout-hiz = <3>;
		sound-name-prefix = "SpkrLeft";
		#sound-dai-cells = <1>;
	};
};

&rxmacro { status = "okay"; };
&txmacro { status = "okay"; };
&vamacro { status = "okay"; };

&swr1 {
	status = "okay";

	wcd_rx: codec@0,4 {
		compatible = "sdw20217010d00";
		reg = <0 4>;
		qcom,rx-port-mapping = <1 2 3 4 5>;
	};
};

&swr2 {
	status = "okay";

	wcd_tx: codec@0,3 {
		compatible = "sdw20217010d00";
		reg = <0 3>;
		qcom,tx-port-mapping = <1 1 2 3>;
	};
};

&sound {
	compatible = "qcom,sm8450-sndcard";
	model = "Xiaomi-12S-Ultra";
	clocks = <&q6prmcc 39 1>, <&q6prmcc 102 0>, <&q6prmcc 103 0>;
	clock-names = "tdm_ibit", "lpass_hw_macro", "lpass_hw_dcodec";
	audio-routing = "stream0.wrsh_ep1", "MultiMedia1 Playback",
			"stream1.wrsh_ep1", "MultiMedia2 Playback";

	wcd-playback-dai-link {
		link-name = "WCD Playback";

		cpu {
			sound-dai = <&q6apmbedai RX_CODEC_DMA_RX_0>;
		};

		codec {
			sound-dai = <&wcd938x 0>, <&swr1 0>, <&rxmacro 0>;
		};

		platform {
			sound-dai = <&q6apm>;
		};
	};

	wcd-capture-dai-link {
		link-name = "WCD Capture";

		cpu {
			sound-dai = <&q6apmbedai TX_CODEC_DMA_TX_3>;
		};

		codec {
			sound-dai = <&wcd938x 1>, <&swr2 0>, <&txmacro 0>;
		};

		platform {
			sound-dai = <&q6apm>;
		};
	};

	speaker-playback-dai-link {
		link-name = "Primary Spkr Playback";

		cpu {
			sound-dai = <&q6apmbedai TERTIARY_TDM_RX_0>;
		};

		codec {
			sound-dai = <&cs35l41_t 0>, <&cs35l41_b 0>;
		};

		platform {
			sound-dai = <&q6apm>;
		};
	};
};
'''
extra += '''
/* Tertiary TDM to CS35L41: main TLMM GPIO121/122/123/124, mi2s2 functions.
 * Matches vendor tert_tdm_pinctrl + working liuqin reference.
 * (Previously mis-wired onto LPASS LPI gpio19-22 / i2s3 — wrong pad bank.) */
&tlmm {
	tert_tdm_sck: tert-tdm-sck-state {
		pins = "gpio121";
		function = "mi2s2_sck";
		drive-strength = <8>;
		bias-disable;
		output-high;
	};
	tert_tdm_ws: tert-tdm-ws-state {
		pins = "gpio123";
		function = "mi2s2_ws";
		drive-strength = <8>;
		bias-disable;
		output-high;
	};
	tert_tdm_sd0: tert-tdm-sd0-state {
		pins = "gpio122";
		function = "mi2s2_data0";
		drive-strength = <8>;
		bias-disable;
	};
	tert_tdm_sd1: tert-tdm-sd1-state {
		pins = "gpio124";
		function = "mi2s2_data1";
		drive-strength = <8>;
		bias-disable;
	};
};

&q6apmbedai {
	pinctrl-names = "default";
	pinctrl-0 = <&tert_tdm_sck &tert_tdm_ws &tert_tdm_sd0 &tert_tdm_sd1>;
};
'''
extra += open('/mnt/f/thor/work/dts-mainline/scripts/wifi_nodes.dtsi').read()
extra += open('/mnt/f/thor/work/dts-mainline/scripts/usb_otg.dtsi').read()
extra += open('/mnt/f/thor/work/dts-mainline/scripts/modem.dtsi').read()
open(sys.argv[2], 'w', encoding='utf-8').write(s + extra)
PY
cpp -nostdinc -I "$K/include" -I "$Q" -I "$K/arch/arm64/boot/dts" -undef -D__DTS__ \
	-x assembler-with-cpp -o "/tmp/$OUT.cpp.dts" "/tmp/$OUT.dts"
dtc -q -I dts -O dtb -o "$O/$OUT.dtb" "/tmp/$OUT.cpp.dts"
ls -l "$O/$OUT.dtb"
