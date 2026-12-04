#!/usr/bin/env python3
# fix_prop_index.py: 直接修改属性索引常量本身（不新增 case，避免重复）
P = '/mnt/f/thor/work/kernels/linux-6.14/drivers/power/supply/qcom_battmgr.c'
s = open(P, encoding='utf-8').read()

# 1) 移掉 _V2 常量块
i = s.find('/* thor 本地补丁：本机固件（SM8450 + 新 ABI）在 12 号位置多了一个属性，')
if i >= 0:
    j = s.find('#define BATT_CHG_COUNTER_V2\t\t17', i)
    if j > 0:
        j = s.find('\n', j) + 1
        s = s[:i] + s[j:]
        print('已移除 _V2 常量块')

# 2) 移除新增的回调 case 块
i = s.find('\t\tcase BATT_TEMP_V2:')
if i >= 0:
    j = s.find('\t\tcase BATT_MODEL_NAME:', i)
    s = s[:i] + s[j:]
    print('已移除新增 case 块')

# 3) map 恢复用旧常量名
for a, b in [('BATT_TEMP_V2', 'BATT_TEMP'), ('BATT_TECHNOLOGY_V2', 'BATT_TECHNOLOGY'),
             ('BATT_CHG_COUNTER_V2', 'BATT_CHG_COUNTER'), ('BATT_CYCLE_COUNT_V2', 'BATT_CYCLE_COUNT'),
             ('BATT_CHG_FULL_V2', 'BATT_CHG_FULL')]:
    s = s.replace(a, b)
print('map 已恢复常量名')

# 4) 直接改常量的值（本机固件实测：12 号是新属性，13 起整体偏移 +1；15=full，16=cycle，17=counter）
repl = {
    '#define BATT_TEMP\t\t\t12': '#define BATT_TEMP\t\t\t13',
    '#define BATT_TECHNOLOGY\t\t13': '#define BATT_TECHNOLOGY\t\t14',
    '#define BATT_CHG_COUNTER\t14': '#define BATT_CHG_COUNTER\t\t17',
    '#define BATT_CYCLE_COUNT\t15': '#define BATT_CYCLE_COUNT\t\t16',
    '#define BATT_CHG_FULL_DESIGN\t16': '#define BATT_CHG_FULL_DESIGN\t18',
    '#define BATT_CHG_FULL\t\t17': '#define BATT_CHG_FULL\t\t15',
}
for k, v in repl.items():
    if k in s:
        s = s.replace(k, v, 1)
        print('改值:', k.split()[-1], '->', v.split()[-1])
    else:
        print('未命中:', k)

# 5) 加一段说明注释
s = s.replace('/* thor 本地补丁：本机固件', '/* (已合并到常量值) thor 本地补丁：本机固件') if '/* thor 本地补丁：本机固件' in s else s

open(P, 'w', encoding='utf-8').write(s)
print('完成')