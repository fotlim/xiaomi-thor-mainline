#!/bin/bash
# build_panel_obj.sh: 单独编一下新 panel 驱动，先确认语法/API 没错（避免浪费一次全量构建）
set -o pipefail
K=/mnt/f/thor/work/kernels/linux-6.14
export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-
cd "$K" || exit 1

echo "=== 打开 CONFIG_DRM_PANEL_XIAOMI_L138 ==="
./scripts/config --enable DRM_PANEL_XIAOMI_L138 \
	--enable DRM_MSM --enable DRM_MSM_DSI --enable DRM_MSM_DSI_7NM_PHY \
	--enable QCOM_OCMEM --enable QCOM_LLCC --enable BACKLIGHT_CLASS_DEVICE
make olddefconfig >/dev/null 2>&1
grep -E '^CONFIG_(DRM_PANEL_XIAOMI_L138|DRM_MSM|BACKLIGHT_CLASS_DEVICE|QCOM_OCMEM|QCOM_LLCC)=' .config

echo
echo "=== 单独编这个文件 ==="
timeout 1500 make -j6 drivers/gpu/drm/panel/panel-xiaomi-l138-0c-0a.o 2>&1 | tail -30
echo
if [ -f drivers/gpu/drm/panel/panel-xiaomi-l138-0c-0a.o ]; then
	echo "COMPILE_OK"
else
	echo "COMPILE_FAILED"
fi