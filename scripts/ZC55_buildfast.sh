#!/bin/bash
# ZC55: 只同步改动目录的快速构建（drivers/gpu/drm/msm, panel, char）
IMGNAME=${1:-Image-thor-614v21}
set -o pipefail
SRC=/mnt/f/thor/work/kernels/linux-6.14
TMP=/var/tmp/kbuild
OUT=/mnt/f/thor/work/dts-mainline/out

export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-

if [ ! -f "$TMP/Makefile" ]; then
	echo "首次需要全量拷贝（较慢）"
	rm -rf "$TMP"
	cp -a "$SRC" "$TMP" || exit 1
fi

echo "=== 只同步改动目录 ==="
date
for d in drivers/gpu/drm/msm drivers/gpu/drm/panel drivers/char drivers/power/supply drivers/remoteproc drivers/soc/qcom include/linux; do
	if [ -d "$SRC/$d" ]; then
		mkdir -p "$TMP/$d"
		cp -au "$SRC/$d/." "$TMP/$d/" || exit 1
	fi
done
date

# 同步后强制更新 mtime，避免"同秒编辑"导致 make 认为无需重编
for d in drivers/gpu/drm/msm drivers/gpu/drm/panel drivers/char drivers/power/supply drivers/remoteproc drivers/soc/qcom include/linux; do
	if [ -d "$TMP/$d" ]; then
		find "$TMP/$d" -name "*.[ch]" -exec touch {} + 2>/dev/null
	fi
done

cd "$TMP" || exit 1
make olddefconfig >/dev/null 2>&1
./scripts/config --enable DRM_MSM --enable DRM_MSM_DSI --enable DRM_MSM_DSI_7NM_PHY \
	--enable DRM_FBDEV_EMULATION --enable DRM_PANEL_XIAOMI_L138 --enable SM_DISPCC_8450 \
	--enable SM_GPUCC_8450 --enable BACKLIGHT_CLASS_DEVICE --enable RAMCON --enable RTC_DRV_PM8XXX --enable SPI_QCOM_GENI --enable I2C_QCOM_GENI --enable QCOM_Q6V5_PAS --enable QCOM_Q6V5_COMMON --enable QCOM_RPROC_COMMON --enable QCOM_QMI_HELPERS --enable QCOM_PMIC_GLINK --enable RPMSG_CHAR --enable RPMSG_QCOM_GLINK_SMEM >/dev/null 2>&1
make olddefconfig >/dev/null 2>&1

echo "=== 编译 ==="
date
make -j12 Image 2>&1 | tail -12
date

if [ -f "$TMP/arch/arm64/boot/Image" ]; then
	cp -f "$TMP/arch/arm64/boot/Image" "$OUT/boot/$IMGNAME"
	ls -l "$OUT/boot/$IMGNAME"
	echo BUILD_OK
else
	echo BUILD_FAILED
	exit 1
fi
