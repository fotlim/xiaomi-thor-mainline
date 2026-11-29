#!/bin/bash
# 第二批：USB / WiFi / 显示供电 / UART 节点
set -o pipefail
DTS=/mnt/f/thor/work/dts-mainline/dt/merged_vb_01.dts
F=/mnt/f/thor/work/dts-mainline/facts
Q="python3 /mnt/f/thor/work/dts-mainline/scripts/dtsq.py $DTS"

dump() { $Q subtree "$1" > "$F/$2" 2>&1; echo "[dump] $2  ($(wc -l < "$F/$2") lines)"; }

dump '/soc/ssusb@a600000'                              downstream-usb-ssusb.txt
dump '/soc/ssusb@a600000/dwc3@a600000'                 downstream-usb-dwc3.txt
dump '/soc/hsphy@88e3000'                              downstream-usb-hsphy.txt
dump '/soc/qcom,cnss-qca6490@b0000000'                 downstream-wifi-cnss.txt
dump '/soc/display_panel_vci'                          downstream-reg-vci.txt
dump '/soc/display_panel_vddd'                         downstream-reg-vddd.txt
dump '/soc/display_panel_vddio'                        downstream-reg-vddio.txt
dump '/soc/dsi_panel_pwr_supply_L1'                    downstream-dsi-pwr-L1.txt
dump '/soc/qcom,qup_uart@99c000'                       downstream-uart7.txt
dump '/soc/qcom,pcie@1c00000'                          downstream-pcie0.txt
dump '/soc/pinctrl@f000000/cnss_pins'                  downstream-cnss-pins.txt
dump '/soc/pinctrl@f000000/pcie0'                      downstream-pcie0-pinctrl.txt
dump '/soc/qcom,mdss_mdp@ae00000/qcom,mdss_dsi_l1_38_0c_0a_dsc_cmd' downstream-panel-node.txt
echo "[done]"
wc -l "$F"/downstream-*.txt | sort -n | tail -20