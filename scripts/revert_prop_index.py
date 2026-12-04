#!/usr/bin/env python3
# revert_prop_index.py: 把属性索引常量恢复成上游值（保留 service_up 绕行）
import re

P = '/mnt/f/thor/work/kernels/linux-6.14/drivers/power/supply/qcom_battmgr.c'
s = open(P, encoding='utf-8').read()

orig = {
    'BATT_TEMP': 12,
    'BATT_TECHNOLOGY': 13,
    'BATT_CHG_COUNTER': 14,
    'BATT_CYCLE_COUNT': 15,
    'BATT_CHG_FULL_DESIGN': 16,
    'BATT_CHG_FULL': 17,
}
for name, v in orig.items():
    pat = re.compile(r'(#define\s+' + name + r'\s+)\d+')
    s, n = pat.subn(lambda m, vv=v: m.group(1) + str(vv), s, count=1)
    print(name, '->', v, 'replaced', n)

# 去掉我加的那段"本机固件属性索引"注释
i = s.find('/* 本机固件属性索引')
if i >= 0:
    j = s.find('*/', i) + 2
    j = s.find('\n', j) + 1
    s = s[:i] + s[j:]
    print('已移除索引注释')

# 加一条 TODO 说明
s = s.replace('#define BATTMGR_BAT_INFO\t\t0x9',
              '/* TODO(thor): 本机固件的属性索引表与上游不同（实测 12 号是新属性、13 起整体偏移，\n'
              ' * 18/19 号 model_name 与其它属性互换且 payload 长度不同）。index 12 起的映射尚未修好，\n'
              ' * 因此 temp/cycle_count/charge_full/charge_counter/technology 目前不可信。\n'
              ' */\n'
              '#define BATTMGR_BAT_INFO\t\t0x9', 1)

open(P, 'w', encoding='utf-8').write(s)
print('done')