#!/bin/bash
# ZDS: 验证「pstore console 把 printk 卡住」这个假设 —— 把 ramoops 节点删掉再跑 console 探针
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out

echo "=== 造 noram 变体（交付 DTB 去掉 ramoops）==="
python3 "$S/dtb_variant.py" "$O/sm8475-xiaomi-thor-614b.dtb" "$O/thor-noram2.dtb" \
	--drop /reserved-memory/ramoops@a7000000
dtc -I dtb -O dts "$O/thor-noram2.dtb" 2>/dev/null | grep -c ramoops || true

echo "=== 打 console 镜像 ==="
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614usb2" "$S/init_p161.c" 900 \
	"$O/thor-noram2.dtb" "$O/boot/thor-noram2.img" >/dev/null 2>&1
ls -l "$O/boot/thor-noram2.img"
echo "built noram2 (p161 + no ramoops)"