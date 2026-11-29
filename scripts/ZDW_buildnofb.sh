#!/bin/bash
# ZDW: 验证「fbcon(tty0) 的 console 写把 printk 卡住」——
#      用去掉 framebuffer 节点的 DTB（= 没有 tty0 console）跑 console 探针，看 ring 是否恢复正常
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out

python3 "$S/dtb_variant.py" "$O/sm8475-xiaomi-thor-614b.dtb" "$O/thor-nodrm614e.dtb" \
	--drop /chosen/framebuffer@b8000000

BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614usb2" "$S/init_p163.c" 900 \
	"$O/thor-nodrm614e.dtb" "$O/boot/thor-nofb.img" >/dev/null 2>&1
ls -l "$O/boot/thor-nofb.img"
echo "built nofb"