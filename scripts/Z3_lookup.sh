#!/bin/bash
cd /home/builder/thor-mainline/linux || exit 1

echo "=== qcom-rpmh-regulator.c 225-260 ==="
sed -n '225,262p' drivers/regulator/qcom-rpmh-regulator.c
echo
echo "=== qcom-rpmh-regulator.c 430-470 ==="
sed -n '430,470p' drivers/regulator/qcom-rpmh-regulator.c
echo
echo "=== core.c 1160-1205 ==="
sed -n '1160,1205p' drivers/regulator/core.c