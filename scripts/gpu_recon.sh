#!/bin/bash
# gpu_recon.sh: Adreno 730 / SM8450 GPU 主线支持侦察
K=/mnt/f/thor/work/kernels/linux-6.14
C=/var/tmp/kbuild/.config
cd "$K" || exit 1

echo "=== 驱动里 A730 支持 ==="
grep -rn 'A730\|a730\|730' drivers/gpu/drm/msm/adreno/adreno_device.c drivers/gpu/drm/msm/adreno/adreno_gpu.h 2>/dev/null | head -12

echo
echo "=== a6xx_gpu.c 里的 a730 相关 ==="
grep -rn 'a730\|A730' drivers/gpu/drm/msm/adreno/a6xx_gpu.c drivers/gpu/drm/msm/adreno/a6xx_gmu.c 2>/dev/null | head -12

echo
echo "=== sm8450.dtsi GPU 节点 ==="
grep -nE 'gpu@|gmu|adreno|gpucc|GPUCC' arch/arm64/boot/dts/qcom/sm8450.dtsi | head -20

echo
echo "=== 配置 ==="
for s in DRM_MSM DRM_MSM_GPU_STATE DRM_MSM_GMU DRM_MSM_LTO QCOM_GMU QCOM_OCMEM \
	SM_GPUCC_8450 ARM_SMMU QCOM_COMMAND_DB; do
	line=$(grep -E "^CONFIG_${s}=" "$C" 2>/dev/null)
	[ -z "$line" ] && line="MISSING"
	printf '%-28s %s\n' "$s" "$line"
done