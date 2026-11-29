#!/bin/bash
# 用 dtb_variant 关掉不同设备，生成用于「哪个设备导致崩溃」二分法的 DTB + 镜像
set -o pipefail
O=/mnt/f/thor/work/dts-mainline/out
S=/mnt/f/thor/work/dts-mainline/scripts
BASE="$O/thor-ramoops.dtb"
IMG="$O/boot/Image-thor-pin"
export BOOTARGS='console=tty0 loglevel=7 panic=300 iomem=relaxed'

echo "=== 看几个节点的路径 ==="
dtc -q -I dtb -O dts "$BASE" -o /tmp/base.dts
grep -n 'usb@\|ufshc@\|sdhc@\|1d84000' /tmp/base.dts | head -10

mk() {
  local name="$1"; shift
  python3 "$S/dtb_variant.py" "$BASE" "$O/var-$name.dtb" "$@" || return 1
  bash "$S/E4_build_logdump.sh" "$IMG" "$S/init_p7.c" 900 "$O/var-$name.dtb" "$O/boot/thor-$name.img" 7 >/dev/null 2>&1 || return 1
  echo "OK -> $O/boot/thor-$name.img"
}

echo "=== 控制组（什么都不关，预期 SError 30s）==="
cp -f "$BASE" "$O/var-ctl.dtb" 2>/dev/null
bash "$S/E4_build_logdump.sh" "$IMG" "$S/init_p7.c" 900 "$O/var-ctl.dtb" "$O/boot/thor-ctl.img" 7 >/dev/null 2>&1 && echo "OK ctl"

echo "=== X1: 关掉 ufshc ==="
mk x1 --set /soc@0/ufshc@1d84000/status=disabled

echo "=== X2: 关掉 ufshc + usb ==="
python3 "$S/dtb_variant.py" "$O/var-x1.dtb" "$O/var-x2.dtb" --set /soc@0/usb@a600000/status=disabled >/dev/null 2>&1 \
  || python3 "$S/dtb_variant.py" "$O/var-x1.dtb" "$O/var-x2.dtb" --set /soc@0/usb@a000000/status=disabled >/dev/null 2>&1
bash "$S/E4_build_logdump.sh" "$IMG" "$S/init_p7.c" 900 "$O/var-x2.dtb" "$O/boot/thor-x2.img" 7 >/dev/null 2>&1 && echo "OK x2"