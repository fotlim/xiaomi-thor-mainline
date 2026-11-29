#!/bin/bash
K=/home/builder/thor-mainline/linux
C="$K/build/.config"
B="$C.bak-before-ufs"
echo "=== 与早期配置相比，这次多了/少了哪些关键项（只看差异行数）==="
diff <(sort "$B") <(sort "$C") | grep -c '^[<>]'
echo
echo "=== 差异里与 console/drm/fb 相关的 ==="
diff <(sort "$B") <(sort "$C") | grep -E '^[<>]' | grep -iE "FONT|FRAMEBUFFER|FB|CONSOLE|DRM|VT" | head -20
echo
echo "=== 当前关键项 ==="
for k in CONFIG_FRAMEBUFFER_CONSOLE CONFIG_FONT_8x16 CONFIG_FONT_TER16x32 CONFIG_DRM_SIMPLEDRM CONFIG_VT CONFIG_LOGO CONFIG_BOOTPARAM_HOTPLUG_CPU0; do
  grep -E "^${k}=" "$C" || echo "  (未设) $k"
done