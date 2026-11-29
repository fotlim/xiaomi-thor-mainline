#!/bin/bash
cd /home/builder/thor-mainline/linux || exit 1

echo "=== pm8350c vreg table ==="
awk '/pm8350c_regulators\[\]/,/^};/' drivers/regulator/qcom-rpmh-regulator.c
echo
echo "=== ldo9 / ldo10 hw data ==="
grep -n -A12 'pmic5_ldo9_hw_data = ' drivers/regulator/qcom-rpmh-regulator.c
grep -n -A12 'pmic5_ldo10_hw_data = ' drivers/regulator/qcom-rpmh-regulator.c
echo
echo "=== generic pmic5 ldo ranges ==="
grep -n -B2 -A14 'pmic5_ldo_voltages\b' drivers/regulator/qcom-rpmh-regulator.c