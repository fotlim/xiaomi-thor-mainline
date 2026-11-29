#!/usr/bin/env python3
# panel_dump.py: 从手机 live DT 里把 thor 面板节点整棵导出来，生成 DTS 片段
#
# 面板节点在 /proc/device-tree/soc/qcom,mdss_mdp@ae00000/qcom,mdss_dsi_l1_38_0c_0a_dsc_cmd
# （注意：它是 mdss_mdp 的子节点，不是 /soc 下的独立节点）
import subprocess, os, sys

ADB = '/mnt/c/Users/user/android-toolchain/sdk/platform-tools/adb.exe'
NODE = '/proc/device-tree/soc/qcom,mdss_mdp@ae00000/qcom,mdss_dsi_l1_38_0c_0a_dsc_cmd'
OUT = '/mnt/f/thor/work/dts-mainline/out/panel-l1_38_0c_0a.dts'

def sh(cmd):
    r = subprocess.run(cmd, capture_output=True)
    return r.returncode, r.stdout, r.stderr

def ls(path):
    rc, out, err = sh([ADB, 'shell', 'ls', path])
    if rc != 0:
        print('ls 失败:', err.decode('utf-8', 'replace'))
        return []
    return [x for x in out.decode('utf-8', 'replace').split() if x]

def cat(path):
    rc, out, err = sh([ADB, 'exec-out', 'cat', path])
    if rc != 0:
        return None
    return out

def is_string(b):
    if not b or b[-1] != 0:
        return False
    body = b[:-1]
    if not body:
        return True
    printable = sum(1 for c in body if 32 <= c < 127)
    return printable >= len(body) * 0.95

props = ls(NODE)
print('属性数: %d' % len(props))

lines = []
lines.append('/*')
lines.append(' * 从手机 live DT 导出的面板节点（vendor 的 thor 面板）')
lines.append(' * 源: %s' % NODE)
lines.append(' * 用途：写主线 panel 驱动时，timing / init 命令 / DSC 参数都从这里抄')
lines.append(' */')
lines.append('')
lines.append('qcom,mdss_dsi_l1_38_0c_0a_dsc_cmd {')

stats = []
for p in sorted(props):
    if p in ('name', 'phandle'):
        continue
    raw = cat(NODE + '/' + p)
    if raw is None:
        print('  跳过 %s（读不出来）' % p)
        continue
    stats.append((p, len(raw)))
    if is_string(raw):
        s = raw[:-1].decode('utf-8', 'replace')
        # 字符串里如果有 NUL 分隔的多段（这不会是字符串了，前面已过滤）
        lines.append('\t%s = "%s";' % (p, s.replace('"', '\\"')))
    elif len(raw) % 4 == 0 and len(raw) > 0:
        vals = [int.from_bytes(raw[i:i+4], 'big') for i in range(0, len(raw), 4)]
        # 长数组按每行 8 个折行
        chunks = []
        for i in range(0, len(vals), 8):
            chunks.append(' '.join('0x%x' % v for v in vals[i:i+8]))
        lines.append('\t%s = <%s>;' % (p, ('\n\t\t'.join(chunks))))
    else:
        bs = ' '.join('%02x' % b for b in raw)
        lines.append('\t%s = [%s];' % (p, bs))

lines.append('};')
lines.append('')

os.makedirs(os.path.dirname(OUT), exist_ok=True)
open(OUT, 'w', encoding='utf-8').write('\n'.join(lines))
print('写出 %s（%d 字节）' % (OUT, os.path.getsize(OUT)))
print('\n=== 各属性大小（前 25 大）===')
for p, n in sorted(stats, key=lambda x: -x[1])[:25]:
    print('  %-45s %5d 字节' % (p, n))