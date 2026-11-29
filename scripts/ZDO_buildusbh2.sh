#!/bin/bash
# ZDO: 用 DTS 文本改法把 repeater 的 reset 极性换回 ACTIVE_HIGH，再编 DTB + 打镜像
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
K=/mnt/f/thor/work/kernels/linux-6.14
Q=$K/arch/arm64/boot/dts/qcom

python3 - <<'PY'
src = '/mnt/f/thor/work/dts-mainline/out/sm8475-xiaomi-thor.dts'
dst = '/tmp/thor_usbh.dts'
s = open(src, encoding='utf-8').read()
old = 'reset-gpios = <&pm8350c_gpios 7 GPIO_ACTIVE_LOW>;'
new = 'reset-gpios = <&pm8350c_gpios 7 GPIO_ACTIVE_HIGH>;'
if old not in s:
    raise SystemExit('找不到 reset-gpios 那一行')
s = s.replace(old, new, 1)
open(dst, 'w', encoding='utf-8').write(s)
print('ok: ACTIVE_LOW -> ACTIVE_HIGH')
PY

cpp -nostdinc -I "$K/include" -I "$Q" -I "$K/arch/arm64/boot/dts" \
	-undef -D__DTS__ -x assembler-with-cpp -o /tmp/thor_usbh.cpp.dts /tmp/thor_usbh.dts 2>&1 | head -10
dtc -q -I dts -O dtb -o "$O/thor-usbh2.dtb" /tmp/thor_usbh.cpp.dts 2>&1 | head -10
ls -l "$O/thor-usbh2.dtb"
echo "--- 确认 ---"
dtc -I dtb -O dts "$O/thor-usbh2.dtb" 2>/dev/null | sed -n "/repeater@4f/,/};/p" | grep -E 'reset-gpios'

BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614usb2" "$S/init_p143.c" 120 \
	"$O/thor-usbh2.dtb" "$O/boot/thor-usbh2.img" >/dev/null 2>&1
ls -l "$O/boot/thor-usbh2.img"
echo "built usbh2"