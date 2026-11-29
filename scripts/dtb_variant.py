#!/usr/bin/env python3
"""DTB 变体工具：按路径删节点 / 设置或删除属性，输出新 dtb。

用法:
  dtb_variant.py <in.dtb> <out.dtb> [--drop /path] [--set /path/prop=value] [--hex /path/prop=0x..] [--del /path/prop]
"""
import sys, libfdt, subprocess, tempfile, os

def main():
    args = sys.argv[1:]
    if len(args) < 2:
        print(__doc__)
        return 1
    src, dst = args[0], args[1]
    ops = []
    i = 2
    while i < len(args):
        k = args[i]
        if k == '--drop':
            ops.append(('drop', args[i + 1], None)); i += 2
        elif k == '--set':
            path, val = args[i + 1].split('=', 1)
            ops.append(('set', path, val)); i += 2
        elif k == '--hex':
            path, val = args[i + 1].split('=', 1)
            ops.append(('hex', path, int(val, 0))); i += 2
        elif k == '--del':
            ops.append(('del', args[i + 1], None)); i += 2
        else:
            print('unknown op', k); return 1

    # 先用 dtc 重新打包并加 8KB 余量，否则 libfdt 改属性会 FDT_ERR_NOSPACE
    tmp = dst + '.slack'
    r = subprocess.run(['dtc', '-q', '-I', 'dtb', '-O', 'dtb', '-p', '8192',
                        src, '-o', tmp], stderr=subprocess.DEVNULL)
    if r.returncode != 0:
        print('dtc 预处理失败', r.returncode); return 1

    data = bytearray(open(tmp, 'rb').read())
    fdt = libfdt.Fdt(data)

    for op, path, val in ops:
        if op == 'drop':
            off = fdt.path_offset(path)
            if off < 0:
                print('  drop: 找不到', path); continue
            fdt.del_node(off)
            print('  dropped', path)
        else:
            prop = path.rsplit('/', 1)[1]
            parent = path.rsplit('/', 1)[0] or '/'
            poff = fdt.path_offset(parent)
            if poff < 0:
                print('  设置失败(无此父节点):', parent); continue
            if op == 'set':
                fdt.setprop_str(poff, prop, val)
            elif op == 'hex':
                fdt.setprop_u64(poff, prop, val)
            elif op == 'del':
                try:
                    fdt.delprop(poff, prop)
                except Exception as e:
                    print('  delprop 失败:', e)
            print('  ', op, path)

    size = fdt.pack()
    out = bytes(fdt.as_bytearray())
    open(dst, 'wb').write(out)
    print(f'wrote {dst} ({len(out)} bytes, pack={size})')
    return 0

sys.exit(main() or 0)