#!/bin/bash
# ZDD: 用新 DTB（含 ADC 通道）跑 p155 摸底：看 adc5 还报不报错、IIO 通道出没出来
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
python3 "$S/dtb_variant.py" "$O/sm8475-xiaomi-thor-614b.dtb" "$O/thor-nodrm614d.dtb" \
	--drop /chosen/framebuffer@b8000000 >/dev/null
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614usb2" "$S/init_p155.c" 60 \
	"$O/thor-nodrm614d.dtb" "$O/boot/thor-therm2.img" >/dev/null 2>&1
ls -l "$O/boot/thor-therm2.img"
echo "built therm2 (p155 + adc dtb)"