#!/usr/bin/env python3
# gen_panel_cmds.py: 从 out/panel-l1_38_0c_0a.dts 里把某个 timing 的
# on-command / off-command 抽出来，生成 C 数组头文件（供 panel 驱动用）。
#
# vendor 的 DSI 命令格式（7 字节头 + payload）：
#   [dtype][last][vc][ack][wait_hi][wait_lo][len] + payload[len...]
import re, sys

SRC = '/mnt/f/thor/work/dts-mainline/out/panel-l1_38_0c_0a.dts'
OUT = '/mnt/f/thor/work/dts-mainline/out/panel-xiaomi-l138-cmds.h'
TIMING = sys.argv[1] if len(sys.argv) > 1 else 'timing@wqhd_60hz_index_00'

lines = open(SRC, encoding='utf-8', errors='replace').read().split('\n')

# 定位 timing 节点
start = None
for i, l in enumerate(lines):
    if TIMING + ' {' in l:
        start = i
        break
if start is None:
    raise SystemExit('找不到 %s' % TIMING)
indent = len(lines[start]) - len(lines[start].lstrip('\t'))
end = None
for i in range(start + 1, len(lines)):
    s = lines[i]
    if s.strip() == '};' and (len(s) - len(s.lstrip('\t'))) == indent:
        end = i
        break

def get_prop(key):
    """返回该属性的字节流（支持 [hex..] 和 <0x........> 两种写法）"""
    i = start
    while i < end:
        s = lines[i].strip()
        if s.startswith(key + ' ='):
            body = s
            while body.count('[') > body.count(']') and i + 1 < end:
                i += 1
                body += ' ' + lines[i].strip()
            body = body.split('=', 1)[1]
            out = bytearray()
            # 先看是不是 <0x...> 形式
            if body.strip().startswith('<'):
                for w in re.findall(r'0x([0-9a-f]+)', body):
                    v = int(w, 16)
                    out += v.to_bytes(4, 'big')
                return bytes(out)
            # 否则按 [xx xx ..] 字节
            for b in re.findall(r'\b([0-9a-f]{2})\b', body):
                out.append(int(b, 16))
            return bytes(out)
        i += 1
    return b''

on = get_prop('qcom,mdss-dsi-on-command')
off = get_prop('qcom,mdss-dsi-off-command')

def parse(buf):
    """拆成 [(dtype, wait_ms, payload), ...]"""
    res = []
    i = 0
    while i + 7 <= len(buf):
        dtype = buf[i]
        last = buf[i + 1]
        vc = buf[i + 2]
        ack = buf[i + 3]
        wait = (buf[i + 4] << 8) | buf[i + 5]
        ln = buf[i + 6]
        payload = buf[i + 7:i + 7 + ln]
        if len(payload) < ln:
            res.append((dtype, wait, payload, 'TRUNCATED'))
            break
        res.append((dtype, wait, payload, 'last=%d ack=0x%02x vc=%d' % (last, ack, vc)))
        i += 7 + ln
    return res

on_pk = parse(on)
off_pk = parse(off)
print('on-command: %d 字节, %d 包' % (len(on), len(on_pk)))
print('off-command: %d 字节, %d 包' % (len(off), len(off_pk)))
print('\n=== on-command 前 12 包 ===')
for dtype, wait, payload, info in on_pk[:12]:
    print('  type=0x%02x len=%d wait=%d  %-30s  %s' %
          (dtype, len(payload), wait, ' '.join('%02x' % b for b in payload[:12]), info))

def emit_array(f, name, buf):
    f.write('static const u8 %s[] = {\n' % name)
    for i in range(0, len(buf), 16):
        f.write('\t' + ', '.join('0x%02x' % b for b in buf[i:i+16]) + ',\n')
    f.write('};\n\n')

with open(OUT, 'w', encoding='utf-8') as f:
    f.write('// SPDX-License-Identifier: GPL-2.0-only\n')
    f.write('/*\n * 自动生成，别手改：scripts/gen_panel_cmds.py\n')
    f.write(' * 来源: out/panel-l1_38_0c_0a.dts 的 %s\n' % TIMING)
    f.write(' * vendor 的 DSI 命令是 7 字节头 + payload：\n')
    f.write(' *   [dtype][last][vc][ack][wait_hi][wait_lo][len] + payload\n')
    f.write(' */\n\n')
    emit_array(f, 'l138_on_cmd', on)
    emit_array(f, 'l138_off_cmd', off)

print('\n写出 %s' % OUT)