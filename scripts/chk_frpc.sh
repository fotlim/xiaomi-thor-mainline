#!/bin/bash
IMG=${1:-/mnt/f/thor/work/dts-mainline/out/boot/Image-thor-614frpc2}
for s in "fastrpc" "adsprpc" "FASTRPC_IOCTL_INIT_CREATE_STATIC" "fastrpc-adsp"; do
	n=$(grep -c "$s" "$IMG" 2>/dev/null)
	echo "$s: ${n:-0}"
done
echo "--- config ---"
grep -E '^CONFIG_QCOM_FASTRPC=' /var/tmp/kbuild/.config
echo "--- object ---"
ls -l /var/tmp/kbuild/drivers/misc/fastrpc.o 2>/dev/null || echo "no fastrpc.o"