#!/bin/bash
K=/home/builder/thor-mainline/linux
echo "=== 各 GCC 驱动是否有 GDSC 实现 ==="
for f in gcc-sm8450.c gcc-sm8250.c gcc-sm8150.c; do
  n=$(grep -c "GDSC(" "$K/drivers/clk/qcom/$f" 2>/dev/null || echo 0)
  echo "  $f : GDSC 定义 $n 个"
done
echo
echo "=== 树里是否存在 sm8450 的 gcc dt-binding 头 ==="
ls "$K"/include/dt-bindings/clock/qcom,gcc-sm8450.h 2>/dev/null && \
  grep -n "UFS_PHY_GDSC\|UFS_CARD_GDSC" "$K/include/dt-bindings/clock/qcom,gcc-sm8450.h" || \
  echo "  (没有 qcom,gcc-sm8450.h)"
echo
echo "=== DTB 里 ufshc / ufs phy 的 power-domains 原始值 ==="
python3 - <<'PY'
import libfdt
f = libfdt.Fdt(bytearray(open('/mnt/f/thor/work/dts-mainline/out/sm8475-xiaomi-thor.dtb','rb').read()))
for p in ('/soc@0/ufshc@1d84000', '/soc@0/phy@1d80000'):
    off = f.path_offset(p)
    try:
        pd = bytes(f.getprop(off, 'power-domains'))
        ph = int.from_bytes(pd[0:4], 'big')
        arg = int.from_bytes(pd[4:8], 'big')
        name = f.get_name(f.node_offset_by_phandle(ph)) if ph else '?'
        print(f'  {p}: phandle=0x{ph:x} ({name}) arg={arg}')
    except Exception as e:
        print(f'  {p}: 无 power-domains')
PY