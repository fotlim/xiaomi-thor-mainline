#!/usr/bin/env python3
# fix_prop_index2.py: 用正则把剩余常量值改成新固件的索引
import re

P = '/mnt/f/thor/work/kernels/linux-6.14/drivers/power/supply/qcom_battmgr.c'
s = open(P, encoding='utf-8').read()
vals = {
    'BATT_TECHNOLOGY': 14,
    'BATT_CHG_COUNTER': 17,
    'BATT_CYCLE_COUNT': 16,
    'BATT_CHG_FULL_DESIGN': 18,
    'BATT_CHG_FULL': 15,
}
for name, v in vals.items():
    pat = re.compile(r'(#define\s+' + name + r'\s+)\d+')
    s, n = pat.subn(lambda m, vv=v: m.group(1) + str(vv), s, count=1)
    print(name, '->', v, 'replaced', n)

# 加注释说明（一次性）
if '本机固件属性索引' not in s:
    s = s.replace('#define BATT_STATUS\t\t\t0',
                  '/* 本机固件属性索引：实测 13=temp 14=technology 15=charge_full\n'
                  ' * 16=cycle_count 17=charge_counter（12 号是新属性，13 起整体偏移 +1）\n'
                  ' */\n'
                  '#define BATT_STATUS\t\t\t0', 1)

open(P, 'w', encoding='utf-8').write(s)
print('done')