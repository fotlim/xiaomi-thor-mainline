#!/bin/bash
# check_strings.sh: 检查关键字符串是否在 Image / 源码 / 构建副本里
IMG=/mnt/f/thor/work/dts-mainline/out/boot/Image-thor-614adsp14
SRC=/mnt/f/thor/work/kernels/linux-6.14/drivers/power/supply/qcom_battmgr.c
BLD=/var/tmp/kbuild/drivers/power/supply/qcom_battmgr.c
for s in thor-sweep thor-notif thor-batt; do
	printf '%-12s img=%s src=%s bld=%s\n' "$s" \
		"$(grep -c "$s" "$IMG" 2>/dev/null || echo 0)" \
		"$(grep -c "$s" "$SRC" 2>/dev/null || echo 0)" \
		"$(grep -c "$s" "$BLD" 2>/dev/null || echo 0)"
done
echo "--- bld 里 swept2 ---"
grep -c 'swept2' "$BLD" 2>/dev/null || echo 0
echo "--- bld 文件时间 vs 源码 ---"
ls -l --time-style=+%H:%M:%S "$SRC" "$BLD" 2>/dev/null | awk '{print $6, $7}'