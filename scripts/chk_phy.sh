#!/bin/bash
# chk_phy.sh: 检查 PHY 驱动是否编入镜像
echo "=== 对象文件 ==="
ls -l /var/tmp/kbuild/drivers/phy/qualcomm/phy-qcom-qmp-pcie*.o 2>/dev/null || echo "无 .o"
echo
echo "=== 镜像中的 compatible 字符串 ==="
for img in /mnt/f/thor/work/dts-mainline/out/boot/Image-thor-614bn2 \
           /mnt/f/thor/work/dts-mainline/out/boot/Image-thor-614wifi2 \
           /mnt/f/thor/work/dts-mainline/out/boot/Image-thor-614bn; do
	if [ -f "$img" ]; then
		n=$(grep -c 'sm8450-qmp-gen4x2-pcie-phy' "$img" 2>/dev/null || true)
		echo "$(basename $img): ${n:-0}"
	fi
done
echo
echo "=== 当前 arch/arm64/boot/Image ==="
ls -l /var/tmp/kbuild/arch/arm64/boot/Image
n=$(grep -c 'sm8450-qmp-gen4x2-pcie-phy' /var/tmp/kbuild/arch/arm64/boot/Image 2>/dev/null || true)
echo "current Image: ${n:-0}"