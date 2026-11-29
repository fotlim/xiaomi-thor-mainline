#!/bin/bash
C=/home/builder/thor-mainline/linux/build/.config
echo "=== 控制台相关 ==="
for k in VT CONSOLE_TRANSLATIONS FRAMEBUFFER_CONSOLE DRM_FBDEV_EMULATION FONTS FONT_SUPPORT FONT_8x16 FONT_SUN12x22 FONT_TER16x32 FONT_10x18 DRM_SIMPLEDRM DRM; do
  a=$(grep -E "^CONFIG_${k}=" "$C" | head -1)
  b=$(grep -E "^# CONFIG_${k} is not set" "$C" | head -1)
  if [ -n "$a" ]; then echo "  $a"; elif [ -n "$b" ]; then echo "  $b"; else echo "  (缺失) $k"; fi
done
echo
echo "=== FONT_TER16x32 的依赖要求 ==="
sed -n '/^config FONT_TER16x32/,/^config /p' /home/builder/thor-mainline/linux/lib/fonts/Kconfig