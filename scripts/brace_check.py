#!/usr/bin/env python3
# brace_check.py: 检查 C 文件花括号平衡并定位问题函数
import sys

P = sys.argv[1] if len(sys.argv) > 1 else \
    '/mnt/f/thor/work/kernels/linux-6.14/drivers/power/supply/qcom_battmgr.c'
lines = open(P, encoding='utf-8').read().split('\n')
depth = 0
func_start = 0
for n, l in enumerate(lines, 1):
    code = l
    # 去掉行注释和块注释内容（简化：不处理跨行块注释）
    if '/*' in code:
        code = code.split('/*')[0]
    if '//' in code:
        code = code.split('//')[0]
    if '"' in code or "'" in code:
        # 去掉字符串内容
        out = []
        i2 = 0
        while i2 < len(code):
            c = code[i2]
            if c in '"\'':
                q = c
                i2 += 1
                while i2 < len(code) and code[i2] != q:
                    if code[i2] == '\\':
                        i2 += 1
                    i2 += 1
                i2 += 1
                continue
            out.append(c)
            i2 += 1
        code = ''.join(out)
    d = code.count('{') - code.count('}')
    prev = depth
    depth += d
    if prev == 0 and d > 0:
        func_start = n
    if depth == 0 and prev > 0:
        pass
    if depth < 0:
        print('NEGATIVE at line', n, ':', l.strip()[:80])
        break
print('final depth =', depth)
print('last function started near line', func_start)