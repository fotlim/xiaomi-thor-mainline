#!/bin/bash
# 恢复 arm64 配置 → 打开 UFS（内建）→ 编译 Image-thor-ufs
set -o pipefail
export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-
K=/home/builder/thor-mainline/linux
O=/mnt/f/thor/work/dts-mainline/out
CFG="$K/build/.config"
BAK="$CFG.bak-before-ufs"

echo "=== 恢复备份（若当前配置已被 x86 污染）==="
if grep -q '^CONFIG_ARCH_QCOM=y' "$CFG" 2>/dev/null; then
  echo "  当前配置正常，保留"
else
  cp -f "$BAK" "$CFG" && echo "  已从备份恢复"
fi

cd "$K" || exit 1
S=scripts/config

echo "=== 打开存储 / PHY ==="
"$S" --file "$CFG" --enable SCSI
"$S" --file "$CFG" --enable SCSI_UFSHCD
"$S" --file "$CFG" --enable SCSI_UFSHCD_PLATFORM
"$S" --file "$CFG" --enable SCSI_UFS_QCOM
"$S" --file "$CFG" --enable PHY_QCOM_QMP
"$S" --file "$CFG" --enable PHY_QCOM_QMP_UFS
"$S" --file "$CFG" --enable BLK_DEV_SD
"$S" --file "$CFG" --enable EFI_PARTITION
"$S" --file "$CFG" --enable PARTITION_ADVANCED

echo "=== olddefconfig ==="
make O=build olddefconfig 2>&1 | tail -2

echo "=== 二次强制（防止 default 把它降成 m）==="
"$S" --file "$CFG" --set-val PHY_QCOM_QMP y
"$S" --file "$CFG" --set-val PHY_QCOM_QMP_UFS y
"$S" --file "$CFG" --set-val SCSI_UFS_QCOM y
make O=build olddefconfig 2>&1 | tail -2

echo "=== 确认 ==="
for k in ARCH_QCOM SCSI SCSI_UFSHCD_PLATFORM SCSI_UFS_QCOM PHY_QCOM_QMP PHY_QCOM_QMP_UFS BLK_DEV_SD EFI_PARTITION DEVTMPFS_MOUNT; do
  a=$(grep -E "^CONFIG_${k}=" "$CFG" | head -1); b=$(grep -E "^# CONFIG_${k} is not set" "$CFG" | head -1)
  echo "  ${a:-${b:-（缺失）}}"
done

echo "=== 编译 Image（交叉编译）==="
make O=build -j"$(nproc)" Image 2>&1 | tail -6
RC=${PIPESTATUS[0]}
echo "  make exit=$RC"
ls -l build/arch/arm64/boot/Image
cp -f build/arch/arm64/boot/Image "$O/boot/Image-thor-ufs"
ls -l "$O/boot/Image-thor-ufs"