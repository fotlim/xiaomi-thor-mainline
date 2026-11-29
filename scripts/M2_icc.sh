#!/bin/bash
K=/home/builder/thor-mainline/linux
C="$K/build/.config"
echo "=== interconnect 相关配置 ==="
grep -E "^CONFIG_INTERCONNECT" "$C"
echo
echo "=== 树里 SM8450 interconnect 驱动是否存在 ==="
ls "$K/drivers/interconnect/qcom/" | grep -i "sm8450\|sm8475" || echo "  (没有 sm8450.c)"
echo
echo "=== 该驱动对应的 Kconfig 符号 ==="
grep -n -B2 -A8 "SM8450" "$K/drivers/interconnect/qcom/Kconfig" | head -30
echo
echo "=== DTB 里 NOC 节点的 compatible ==="
python3 - <<'PY'
import libfdt
f = libfdt.Fdt(bytearray(open('/mnt/f/thor/work/dts-mainline/out/sm8475-xiaomi-thor.dtb','rb').read()))
def walk(off, path, out):
    try:
        node = f.first_subnode(off)
    except Exception:
        return
    while True:
        try:
            nm = f.get_name(node)
        except Exception:
            break
        full = path + '/' + nm
        out.append((full, node))
        walk(node, full, out)
        try:
            node = f.next_subnode(node)
        except Exception:
            break
out = []
walk(0, '', out)
for p, off in out:
    if any(k in p for k in ('noc@', 'noc', 'virt')):
        try:
            comp = bytes(f.getprop(off, 'compatible')).split(b'\0')[0].decode()
        except Exception:
            comp = '?'
        try:
            st = f.getprop(off, 'status').as_str()
        except Exception:
            st = '(默认 enabled)'
        print(f'  {p:45s} {comp:35s} status={st}')
PY