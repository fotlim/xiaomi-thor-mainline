#!/bin/bash
K=/home/builder/thor-mainline/linux
echo "=== sm8450.dtsi 里 apps_rsc 节点（完整） ==="
sed -n '4373,4420p' "$K/arch/arm64/boot/dts/qcom/sm8450.dtsi"
echo
echo "=== 是否有 power-domains（可能需要 rpmhpd，循环依赖）==="
sed -n '4373,4420p' "$K/arch/arm64/boot/dts/qcom/sm8450.dtsi" | grep -n "power-domain"
echo
echo "=== DTB 里 rsc 的 power-domains 原始字节 ==="
python3 - <<'PY'
import libfdt
f = libfdt.Fdt(bytearray(open('/mnt/f/thor/work/dts-mainline/out/sm8475-xiaomi-thor.dtb','rb').read()))
off = f.path_offset('/soc@0/rsc@17a00000')
for n in ('power-domains', 'power-domain-names', 'clocks', 'clock-names', 'status'):
    try:
        raw = bytes(f.getprop(off, n))
        if n == 'status':
            print('  status =', raw.decode())
        else:
            print(f'  {n} =', [int.from_bytes(raw[i:i+4],"big") for i in range(0,len(raw)-3,4)])
    except Exception:
        print(f'  {n} = (无)')
PY