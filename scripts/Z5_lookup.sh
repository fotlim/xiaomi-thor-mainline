#!/bin/bash
cd /home/builder/thor-mainline/linux || exit 1

echo "=== does qcom-rpmh-regulator.c know pm8350c? ==="
grep -c . drivers/regulator/qcom-rpmh-regulator.c
grep -n 'pm8350c' drivers/regulator/qcom-rpmh-regulator.c | head
echo "=== of_match entries ==="
grep -n 'rpmh_regulator_match_table\|\.compatible = "qcom,pm' drivers/regulator/qcom-rpmh-regulator.c | head -40
echo "=== ldo range tables ==="
grep -n 'ldo_voltages\|ldo2_voltages\|ldo9_voltages\|ldo10_voltages' drivers/regulator/qcom-rpmh-regulator.c | head -20