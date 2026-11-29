#!/bin/bash
K=/home/builder/thor-mainline/linux
CFG="$K/build/.config"
echo "=== 配置里所有 UFS / QMP 相关 ==="
grep -iE "UFS|QMP" "$CFG" | head -30
echo
echo "=== SCSI_UFS_QCOM 的 Kconfig ==="
sed -n '/config SCSI_UFS_QCOM$/,/^config /p' "$K/drivers/ufs/host/Kconfig" | head -30
echo
echo "=== PHY_QCOM_QMP_UFS 的 Kconfig ==="
grep -n -A16 "config PHY_QCOM_QMP_UFS" "$K/drivers/phy/qualcomm/Kconfig" | head -30
echo
echo "=== SYMBOL_UFS 依赖（看 make 的依赖解析）==="
cd "$K" && make O=build ARCH=arm64 -s printvars 2>/dev/null | head -2