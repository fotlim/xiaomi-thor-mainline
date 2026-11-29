#!/bin/bash
# check_msm_config.sh: 看看为什么 CONFIG_DRM_MSM 没进去
set -o pipefail
K=/mnt/f/thor/work/kernels/linux-6.14
export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-
cd "$K" || exit 1

echo "=== 当前 .config ==="
grep -E 'CONFIG_DRM_MSM' .config || echo '(没有 DRM_MSM 行)'

echo
echo "=== 打开试试 ==="
./scripts/config --enable DRM_MSM
make olddefconfig >/dev/null 2>&1
echo "--- olddefconfig 之后 ---"
grep -E 'CONFIG_DRM_MSM|CONFIG_DRM=' .config || echo '(还是没有)'

echo
echo "=== Kconfig 里 DRM_MSM 的依赖 ==="
sed -n '/^config DRM_MSM$/,/^config /p' drivers/gpu/drm/msm/Kconfig | head -30

echo
echo "=== 相关依赖项当前值 ==="
grep -E '^CONFIG_(DRM|DRM_KMS_HELPER|DRM_GEM_SHMEM_HELPER|COMMON_CLK|IOMMU_SUPPORT|ARCH_QCOM|QCOM_COMMAND_DB|ARM_SMMU)=|^# CONFIG_(ARCH_QCOM|QCOM_COMMAND_DB) is not set' .config