#!/bin/bash
# ZR14: revert apr.c to pristine (remove thor audio bypass), reset config from F: base,
#       comprehensive config, build Image-thor-r14noapr. Tests battery-interference hypothesis.
set -o pipefail
export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-
T=/var/tmp/kbuild
S=/mnt/f/thor/work/dts-mainline/scripts
F=/mnt/f/thor/work/kernels/linux-6.14
OUT=/mnt/f/thor/work/dts-mainline/out/boot

# 1) 重新解出原始 apr.c 并还原到构建树
tar -xJf "$F.tar.xz" -C /tmp linux-6.14/drivers/soc/qcom/apr.c 2>/dev/null
cp /tmp/linux-6.14/drivers/soc/qcom/apr.c "$T/drivers/soc/qcom/apr.c" || exit 1
echo "apr.c reverted; thor markers left: $(grep -c thor $T/drivers/soc/qcom/apr.c)"

# 2) 重置 .config 为 F: 树基础(arm64)，再跑综合 config
cp "$F/.config" "$T/.config" || exit 1
cd "$T" || exit 1
bash "$S/fix_adsp_cfg2.sh" >/dev/null 2>&1
./scripts/config --enable DRM_MSM --enable DRM_MSM_DSI --enable DRM_MSM_DSI_7NM_PHY \
  --enable DRM_FBDEV_EMULATION --enable DRM_PANEL_XIAOMI_L138 \
  --enable SM_DISPCC_8450 --enable SM_GPUCC_8450 --enable RAMCON >/dev/null 2>&1
make olddefconfig >/dev/null 2>&1
echo "DRM_DSC=y? $(grep -c '^CONFIG_DRM_DSC=y' .config)  APR=y? $(grep -c '^CONFIG_QCOM_APR=y' .config)  BATTMGR=y? $(grep -c '^CONFIG_BATTERY_QCOM_BATTMGR=y' .config)  PMICGLINK=y? $(grep -c '^CONFIG_QCOM_PMIC_GLINK=y' .config)"

# 3) 构建
make -j12 Image 2>&1 | tail -5
cp arch/arm64/boot/Image "$OUT/Image-thor-r14noapr" || exit 1
ls -l --time-style=+%H:%M "$OUT/Image-thor-r14noapr"
echo BUILD_DONE
