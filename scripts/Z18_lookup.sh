#!/bin/bash
cd /home/builder/thor-mainline/linux || exit 1

echo "=== pmic5_pldo / pmic5_nldo 电压范围 ==="
grep -n -B3 -A10 'pmic5_pldo = {\|pmic5_nldo = {' drivers/regulator/qcom-rpmh-regulator.c
echo
echo "=== REGULATOR_LINEAR_RANGE 宏 ==="
grep -rn 'define REGULATOR_LINEAR_RANGE' include/linux/regulator/driver.h