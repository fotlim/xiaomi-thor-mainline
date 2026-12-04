#!/bin/bash
# check_sweep.sh: 检查 thor_sweep 是否进了 Image / 源码 / 构建副本
IMG=/mnt/f/thor/work/dts-mainline/out/boot/Image-thor-614batt4
SRC=/mnt/f/thor/work/kernels/linux-6.14/drivers/power/supply/qcom_battmgr.c
BLD=/var/tmp/kbuild/drivers/power/supply/qcom_battmgr.c
printf 'thor_sweep  img=%s src=%s bld=%s\n' \
	"$(grep -c thor_sweep "$IMG" 2>/dev/null || echo 0)" \
	"$(grep -c thor_sweep "$SRC" 2>/dev/null || echo 0)" \
	"$(grep -c thor_sweep "$BLD" 2>/dev/null || echo 0)"
echo "--- 构建副本里 param 行 ---"
grep -n 'module_param_string' "$BLD" 2>/dev/null | head -3
echo "--- 对象文件是否有 param ---"
ls -l /var/tmp/kbuild/drivers/power/supply/qcom_battmgr.o 2>/dev/null