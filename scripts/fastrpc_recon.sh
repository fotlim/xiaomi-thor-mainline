#!/bin/bash
# fastrpc_recon.sh
K=/mnt/f/thor/work/kernels/linux-6.14
C=/var/tmp/kbuild/.config
cd "$K" || exit 1

echo "=== fastrpc 驱动/UAPI ==="
ls drivers/misc/fastrpc.c 2>/dev/null
ls include/uapi/misc/fastrpc.h 2>/dev/null
echo
echo "=== 配置 ==="
for s in QCOM_FASTRPC RPMSG_QCOM_GLINK_SMEM QCOM_Q6V5_PAS; do
	line=$(grep -E "^CONFIG_${s}=" "$C" 2>/dev/null); [ -z "$line" ] && line="MISSING"
	printf '%-22s %s\n' "$s" "$line"
done
echo
echo "=== UAPI 里的 PD / attrs 相关 ==="
grep -nE 'FASTRPC_MODE|FASTRPC_ATTRS|PD|UNSIGNED|unsigned|DOMAIN|domain|FASTRPC_IOCTL' include/uapi/misc/fastrpc.h 2>/dev/null | head -40
echo
echo "=== 主线 fastrpc 是否支持 user PD / setmode ==="
grep -nE 'user.?pd|USERPD|unsigned|FASTRPC_MODE|setmode|init_create|create_pd|PD_' drivers/misc/fastrpc.c 2>/dev/null | head -25