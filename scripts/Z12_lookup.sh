#!/bin/bash
cd /home/builder/thor-mainline/linux || exit 1

echo "=== rpmh_regulator_init_vreg 尾部 ==="
sed -n '470,520p' drivers/regulator/qcom-rpmh-regulator.c
echo
echo "=== rpmh_regulator_probe ==="
awk '/static int rpmh_regulator_probe/,/^}/' drivers/regulator/qcom-rpmh-regulator.c
echo
echo "=== apply_uV 在哪里被设置 ==="
grep -rn 'apply_uV' drivers/regulator/core.c drivers/regulator/of_regulator.c | head