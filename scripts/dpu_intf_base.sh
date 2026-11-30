#!/bin/bash
# dpu_intf_base.sh: 找 SM8450 DPU 里 INTF 块的基址偏移
K=/mnt/f/thor/work/kernels/linux-6.14
D=$K/drivers/gpu/drm/msm/disp/dpu1
echo "=== catalog 目录里 sm8450/sm8350 相关 ==="
ls $D/catalog/ | grep -iE '8450|8350' | head
echo
F=$(ls $D/catalog/*8450*.h 2>/dev/null | head -1)
echo "用文件: $F"
echo
echo "=== INTF 定义 ==="
grep -n -A4 'intf' "$F" 2>/dev/null | head -40
echo
echo "=== MDP_TOP / INTF 的偏移宏 ==="
grep -rn 'define MDP_TOP\|INTF_0_OFFSET\|0xae36000\|MDP_INTF' $D/*.h $D/*.c 2>/dev/null | head -10