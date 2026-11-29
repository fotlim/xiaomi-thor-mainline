#!/bin/bash
# 真机 FDT 反编译 + 关键信息速览
set -o pipefail
D=/mnt/f/thor/work/dts-mainline/dt/device
cd "$D" || exit 1

dtc -I dtb -O dts -o thor-fdt.dts thor-fdt.dtb 2> thor-fdt.err
echo "dtc exit=$?  lines=$(wc -l < thor-fdt.dts)  warnings=$(grep -c Warning thor-fdt.err)"

echo "=== 根节点属性 ==="
sed -n '1,25p' thor-fdt.dts

echo "=== chosen ==="
grep -n -A6 'chosen {' thor-fdt.dts | head -12

echo "=== 保留内存段落（前 12 条）==="
grep -nE '^\t\t[a-zA-Z0-9_@,.-]+ \{|^\t\t\treg = ' thor-fdt.dts | sed -n '/reserved-memory/,$p' | head -4
awk '/reserved-memory \{/,/^\t\};/' thor-fdt.dts | grep -E '['\''"@a-zA-Z0-9_.-]+ \{|reg = ' | head -30

echo "=== 关键外设节点是否存在 ==="
for n in splash ramoops eusb2_repeater hsphy ufshc ufsphy_mdss_dsi_l1 cnss; do
  printf "%-22s %s\n" "$n" "$(grep -c "$n" thor-fdt.dts)"
done