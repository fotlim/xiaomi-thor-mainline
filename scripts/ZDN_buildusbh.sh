#!/bin/bash
# ZDN: 把 repeater 的 reset-gpios 极性改回 vendor 的 GPIO_ACTIVE_HIGH（物理高电平），
#      因为 vendor DT 里就是 <&pm8350c_gpios 7 GPIO_ACTIVE_HIGH>（flags=0x00）。
#      （我们之前改成 ACTIVE_LOW，物理上变成低电平 —— 也许正好把芯片按在复位里）
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
NODE=/soc@0/geniqup@9c0000/i2c@994000/repeater@4f

echo "=== 原始值 ==="
dtc -I dtb -O dts "$O/sm8475-xiaomi-thor-614b.dtb" 2>/dev/null | sed -n "/repeater@4f/,/};/p" | grep -E 'reset-gpios|gpios'

# cells (7, 0) 打包成 8 字节大端 = 0x0000000700000000
python3 "$S/dtb_variant.py" "$O/sm8475-xiaomi-thor-614b.dtb" "$O/thor-usbh.dtb" \
	--hex "$NODE/reset-gpios=0x0000000700000000"

echo "=== 改完 ==="
dtc -I dtb -O dts "$O/thor-usbh.dtb" 2>/dev/null | sed -n "/repeater@4f/,/};/p" | grep -E 'reset-gpios'

echo "=== 打镜像（p143 控制台探针）==="
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614usb2" "$S/init_p143.c" 120 \
	"$O/thor-usbh.dtb" "$O/boot/thor-usbh.img" >/dev/null 2>&1
ls -l "$O/boot/thor-usbh.img"
echo "built usbh"