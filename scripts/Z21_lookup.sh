#!/bin/bash
cd /home/builder/thor-mainline/linux || exit 1

echo "=== gcc 节点在 dtsi 里的 compatible ==="
grep -n -A6 'clock-controller@100000' arch/arm64/boot/dts/qcom/sm8450.dtsi | head -20
echo "--- sm8475.dtsi 是否覆盖 gcc ---"
grep -n -A6 '&gcc\|gcc:' arch/arm64/boot/dts/qcom/sm8475.dtsi | head -20

echo
echo "=== sm8475 parent_map_3 / parent_data_3 ==="
grep -n -A14 'sm8475_gcc_parent_map_3\[\]\|sm8475_gcc_parent_data_3\[\]' drivers/clk/qcom/gcc-sm8450.c | head -50

echo
echo "=== sm8475 gcc 描述符与 of_match ==="
grep -n 'sm8475_gcc_desc\|qcom,gcc-sm8475\|qcom,gcc-sm8450' drivers/clk/qcom/gcc-sm8450.c | head -20