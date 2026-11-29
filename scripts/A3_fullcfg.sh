#!/bin/bash
C=/home/builder/thor-mainline/linux/build/.config
echo "=== full kernel config (build/.config) ==="
for k in DRM DRM_SIMPLEDRM FB FRAMEBUFFER_CONSOLE FB_SIMPLE SIMPLE_FRAMEBUFFER DRM_FBDEV_EMULATION LOGO VT CONSOLE_TRANSLATIONS FONT_8x16 FONT_TER_16x32 PSTORE PSTORE_RAM PSTORE_CONSOLE PSTORE_PMSG DEVMEM STRICT_DEVMEM ARCH_QCOM SERIAL_QCOM_GENI DRM_MSM SCSI_UFS_QCOM PHY_QCOM_QMP_UFS TYPEC QCOM_SCM; do
  a=$(grep -E "^CONFIG_${k}=" "$C" | head -1)
  b=$(grep -E "^# CONFIG_${k} is not set" "$C" | head -1)
  if [ -n "$a" ]; then echo "  $a"; elif [ -n "$b" ]; then echo "  $b"; else echo "  (absent) $k"; fi
done
echo
echo "=== 我们的 DTB 产物 ==="
ls -l /mnt/f/thor/work/dts-mainline/out/*.dtb 2>/dev/null
ls -l /mnt/f/thor/work/dts-mainline/out/boot/Image-thor 2>/dev/null