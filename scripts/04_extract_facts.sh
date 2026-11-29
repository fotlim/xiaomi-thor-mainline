#!/bin/bash
# 一次性把 thor 下游 DT 里和主线 DTS 相关的事实抓成文本，便于逐项核对
set -o pipefail
DTS=/mnt/f/thor/work/dts-mainline/dt/merged_vb_01.dts
F=/mnt/f/thor/work/dts-mainline/facts
Q="python3 /mnt/f/thor/work/dts-mainline/scripts/dtsq.py $DTS"
mkdir -p "$F"

dump() { $Q subtree "$1" > "$F/$2" 2>&1; echo "[dump] $2  <- $1  ($(wc -l < "$F/$2") lines)"; }
findp() { $Q find "$1" > "$F/$2" 2>&1; echo "[find] $2  <- $1  ($(wc -l < "$F/$2") lines)"; }

findp 'hsphy@'      paths-usb-hsphy.txt
findp 'dwc3@'       paths-usb-dwc3.txt
findp 'qmpphy@'     paths-usb-qmpphy.txt
findp 'wcn'         paths-wcn.txt
findp 'wlan'        paths-wlan.txt
findp 'cnss'        paths-cnss.txt
findp 'display_panel' paths-display-reg.txt
findp 'dsi_panel_pwr' paths-dsi-pwr.txt
findp 'pcie'        paths-pcie.txt
findp 'qcom,qup_uart' paths-uart.txt
findp 'spi@99'      paths-spi99.txt
findp 'qcom,pm8350@1' paths-pm8350.txt

dump '/soc/spi@990000'                       downstream-spi-ts.txt
dump '/soc/pinctrl@f000000/mi_ts_active'     downstream-ts-pinctrl-active.txt
dump '/soc/pinctrl@f000000/pmx_ts_int_suspend' downstream-ts-pinctrl-int.txt
dump '/soc/pinctrl@f000000/pmx_ts_reset_suspend' downstream-ts-pinctrl-rst.txt
dump '/soc/qcom,spmi@c42d000/qcom,pm8350@1/pinctrl@8800/key_vol_up' downstream-key-volup.txt
dump '/soc/qcom,spmi@c42d000/qcom,pm8350c@2/pinctrl@8800/eusb2_reset_ctrl' downstream-eusb2-reset-pinctrl.txt
dump '/soc/qcom,spmi@c42d000/qcom,pmk8350@0/pon_hlos@1300' downstream-pon.txt
dump '/soc/qcom,mdss_dsi_l1_38_0c_0a_dsc_cmd/qcom,mdss-dsi-display-timings/timing@wqhd_120hz_index_01' downstream-panel-120hz.txt
dump '/soc/qcom,mdss_mdp@ae00000/qcom,mdss_dsi_l1_38_0c_0a_dsc_cmd/qcom,mdss-dsi-display-timings/timing@wqhd_120hz_index_01' downstream-panel-120hz-timing.txt
echo "[done]"
ls -la "$F"