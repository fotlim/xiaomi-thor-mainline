#!/bin/bash
cd /home/builder/thor-mainline/linux || exit 1

echo "=== pm8350c_vreg_data ==="
sed -n '1116,1160p' drivers/regulator/qcom-rpmh-regulator.c
echo
echo "=== PMIC5 LDO9 / LDO10 hw data ==="
grep -n 'PMIC5_LDO9\|PMIC5_LDO10\|pmic5_ldo9\|pmic5_ldo10' drivers/regulator/qcom-rpmh-regulator.c | head -20
echo
echo "=== 电压范围表 ==="
grep -n 'static const struct linear_range' drivers/regulator/qcom-rpmh-regulator.c | head -30