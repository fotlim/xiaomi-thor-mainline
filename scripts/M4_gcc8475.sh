#!/bin/bash
K=/home/builder/thor-mainline/linux
echo "=== gcc-sm8475.c 是否存在 ==="
ls -l "$K/drivers/clk/qcom/" | grep -i "8475" || echo "  (没有 8475 驱动文件)"
echo
echo "=== 若有，里面的 gdsc 定义 ==="
if [ -f "$K/drivers/clk/qcom/gcc-sm8475.c" ]; then
  grep -n "struct gdsc\|gdscs\[\]\|UFS_PHY_GDSC" "$K/drivers/clk/qcom/gcc-sm8475.c" | head -20
fi
echo
echo "=== sm8475-gcc 的 of_match 在哪个驱动里 ==="
grep -rn "qcom,sm8475-gcc" "$K/drivers/clk/qcom/" | head
echo
echo "=== 我们的 DTB 里 gcc 节点是否有 power-controller 子节点 ==="
python3 - <<'PY'
import libfdt
f = libfdt.Fdt(bytearray(open('/mnt/f/thor/work/dts-mainline/out/sm8475-xiaomi-thor.dtb','rb').read()))
off = f.path_offset('/soc@0/clock-controller@100000')
print('  gcc node path ok')
try:
    c = f.first_subnode(off)
    n = 0
    while c and c > 0:
        print('   child:', f.get_name(c))
        c = f.next_subnode(c)
        n += 1
    if not n:
        print('   (没有子节点)')
except Exception as e:
    print('   无子节点')
try:
    print('   #power-domain-cells =', bytes(f.getprop(off, '#power-domain-cells')).hex())
except Exception:
    print('   #power-domain-cells 缺失 -> 该设备不是 power-domain provider!')
PY