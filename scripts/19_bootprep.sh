#!/bin/bash
# ① 检查内核配置是否够开机 ② 取 mkbootimg/unpack_bootimg ③ 看原厂 boot.img 头版本
set -o pipefail
K=/home/builder/thor-mainline/linux
W=/home/builder/thor-mainline/tools
mkdir -p "$W"
cd "$W" || exit 1

echo "=== ① 关键 CONFIG 检查 ==="
OPTS="DRM_SIMPLEDRM FRAMEBUFFER_CONSOLE FB SCSI_UFS_QCOM PHY_QCOM_QMP_UFS PHY_QCOM_SNPS_EUSB2
PINCTRL_SM8450 SERIAL_QCOM_GENI USB_DWC3 REGULATOR_QCOM_RPMH QCOM_RPMH QCOM_LLCC QCOM_COMMAND_DB
QCOM_SMEM POWER_RESET_QCOM QCOM_TSENS NVMEM_QCOM_QFPROM ARM_SMMU QCOM_PIL_INFO ARM_QCOM_CPUFREQ_HW
ARM64_4K_PAGES ARCH_QCOM REMOTEPROC_QCOM RPMSG_QCOM_GLINK QCOM_Q6V5_PAS DRM_MSM"
for o in $OPTS; do
  v=$(grep -E "^CONFIG_$o=" "$K/build/.config" 2>/dev/null | head -1)
  [ -z "$v" ] && v="MISSING(not set)"
  printf "  %-26s %s\n" "$o" "$v"
done

echo
echo "=== ② 取 AOSP mkbootimg 工具 ==="
for f in bootimg.h mkbootimg.py unpack_bootimg.py; do
  if [ ! -f "$f" ]; then
    curl -sSL -o "$f" "https://raw.githubusercontent.com/aosp-mirror/platform_system_tools_mkbootimg/main/$f" || echo "  FAIL $f"
  fi
  printf "  %-20s %s bytes\n" "$f" "$(stat -c%s "$f" 2>/dev/null)"
done

echo
echo "=== ③ 原厂 boot_a.img 头信息 ==="
python3 unpack_bootimg.py --boot_img /mnt/c/Users/user/Documents/deepseek-harness/安卓开发/thor-woa/raw/boot_a.img 2>&1 | head -30