#!/bin/bash
# ZC2: 无 console 取全文日志的尝试
#   1) DTB: 从 614b 删掉 /chosen/framebuffer@b8000000（没有 simpledrm → 没有 fbcon → 没有 console）
#   2) bootargs: 不带 console=，log_buf_len=4M
#   3) init: p129 在 18 s 时把 /dev/kmsg 全量落盘
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
BASE="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M"

echo "=== 1) 造 nodrm dtb ==="
python3 "$S/dtb_variant.py" "$O/sm8475-xiaomi-thor-614b.dtb" "$O/thor-nodrm614.dtb" \
	--drop /chosen/framebuffer@b8000000
dtc -I dtb -O dts "$O/thor-nodrm614.dtb" 2>/dev/null | grep -c 'simple-framebuffer' || true

echo "=== 2) 打镜像 ==="
BOOTARGS="$BASE" bash "$S/E4_build_logdump.sh" \
	"$O/boot/Image-thor-614usb" "$S/init_p129.c" 90 \
	"$O/thor-nodrm614.dtb" "$O/boot/thor-klog.img"
ls -l "$O/boot/thor-klog.img"
echo "built klog (p129, WD=90, nodrm dtb, no console, log_buf_len=4M)"