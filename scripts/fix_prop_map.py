#!/usr/bin/env python3
# fix_prop_map.py: 按实测把 SM8350 的属性索引改成新固件的表
#   实测（0~23 号）：13=temp(3300) 14=technology(3) 15=charge_full(4800)
#                    16=cycle_count(516) 17=charge_counter(4860000)
P = '/mnt/f/thor/work/kernels/linux-6.14/drivers/power/supply/qcom_battmgr.c'
s = open(P, encoding='utf-8').read()

if 'BATT_TEMP_V2' in s:
    print('已打过补丁')
    raise SystemExit(0)

# 1) 新索引常量
anchor = '#define BATT_POWER_AVG			23'
add = anchor + '''

/* thor 本地补丁：本机固件（SM8450 + 新 ABI）在 12 号位置多了一个属性，
 * 导致 13 之后的索引整体偏移。实测（读 0~23 号索引并与 Android 基准对照）：
 *   13 = temp (3300 → 33.0℃)          14 = technology (3)
 *   15 = charge_full (4800, 单位 0.001Ah) 16 = cycle_count (516)
 *   17 = charge_counter (4860000 µAh)
 */
#define BATT_TEMP_V2			13
#define BATT_TECHNOLOGY_V2		14
#define BATT_CHG_FULL_V2		15
#define BATT_CYCLE_COUNT_V2		16
#define BATT_CHG_COUNTER_V2		17'''
s = s.replace(anchor, add, 1)

# 2) prop_map 用新索引
s = s.replace('''	[POWER_SUPPLY_PROP_TEMP] = BATT_TEMP,''',
              '''	[POWER_SUPPLY_PROP_TEMP] = BATT_TEMP_V2,''', 1)
s = s.replace('''	[POWER_SUPPLY_PROP_TECHNOLOGY] = BATT_TECHNOLOGY,''',
              '''	[POWER_SUPPLY_PROP_TECHNOLOGY] = BATT_TECHNOLOGY_V2,''', 1)
s = s.replace('''	[POWER_SUPPLY_PROP_CHARGE_COUNTER] =  BATT_CHG_COUNTER,''',
              '''	[POWER_SUPPLY_PROP_CHARGE_COUNTER] =  BATT_CHG_COUNTER_V2,''', 1)
s = s.replace('''	[POWER_SUPPLY_PROP_CYCLE_COUNT] = BATT_CYCLE_COUNT,''',
              '''	[POWER_SUPPLY_PROP_CYCLE_COUNT] = BATT_CYCLE_COUNT_V2,''', 1)
s = s.replace('''	[POWER_SUPPLY_PROP_CHARGE_FULL] = BATT_CHG_FULL,''',
              '''	[POWER_SUPPLY_PROP_CHARGE_FULL] = BATT_CHG_FULL_V2,''', 1)
s = s.replace('''	[POWER_SUPPLY_PROP_CHARGE_FULL_DESIGN] =  BATT_CHG_FULL_DESIGN,''',
              '''	[POWER_SUPPLY_PROP_CHARGE_FULL_DESIGN] =  BATT_CHG_FULL_V2,''', 1)

# 3) 回调里补上新索引的分派（值落到对应字段）
old_case = '''		case BATT_MODEL_NAME:
			strscpy(battmgr->info.model_number, resp->strval.model, BATTMGR_STRING_LEN);'''
new_case = '''		case BATT_TEMP_V2:
			val = le32_to_cpu(resp->intval.value);
			battmgr->status.temperature = DIV_ROUND_CLOSEST(val, 10);
			break;
		case BATT_TECHNOLOGY_V2:
			battmgr->info.technology = le32_to_cpu(resp->intval.value);
			break;
		case BATT_CHG_FULL_V2:
			battmgr->info.last_full_capacity = le32_to_cpu(resp->intval.value);
			break;
		case BATT_CYCLE_COUNT_V2:
			battmgr->info.cycle_count = le32_to_cpu(resp->intval.value);
			break;
		case BATT_CHG_COUNTER_V2:
			battmgr->info.charge_count = le32_to_cpu(resp->intval.value);
			break;
''' + old_case
if old_case in s:
    s = s.replace(old_case, new_case, 1)
    print('回调分派已加')
else:
    print('回调 anchor 未命中')

open(P, 'w', encoding='utf-8').write(s)
print('索引映射已更新')