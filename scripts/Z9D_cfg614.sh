#!/bin/bash
# Z9D: bring the working .config over to linux-6.14 and reconcile it.
set -o pipefail
K=/mnt/f/thor/work/kernels/linux-6.14
N=/home/builder/thor-mainline/linux

cp -f "$N/build/.config" "$K/.config"
cd "$K" || exit 1

export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-
make olddefconfig 2>&1 | tail -4

echo
echo "=== key options in 6.14 config ==="
grep -E '^CONFIG_ARCH_QCOM=|^CONFIG_CLK_SM8450=|^CONFIG_PINCTRL_SM8450=|^CONFIG_PHY_QCOM_QMP_UFS=|^CONFIG_SCSI_UFS|^CONFIG_FRAMEBUFFER_CONSOLE|^CONFIG_VT_CONSOLE|^CONFIG_DETECT_HUNG_TASK=|^CONFIG_SCSI_LOGGING|^CONFIG_DRM_SIMPLEDRM=|^# CONFIG_FRAMEBUFFER_CONSOLE|^# CONFIG_VT_CONSOLE' .config

echo
echo "=== sm8475 compatible consumers in 6.14 (should be empty = no dedicated drivers) ==="
grep -rn 'sm8475' drivers/clk/qcom/gcc-sm8450.c | head -5