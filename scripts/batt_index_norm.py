#!/usr/bin/env python3
# batt_index_norm.py: 用"归一化"方式修正属性索引（最小侵入，不动共享常量，避免 case 冲突）
P = '/mnt/f/thor/work/kernels/linux-6.14/drivers/power/supply/qcom_battmgr.c'
s = open(P, encoding='utf-8').read()

if 'BATT_FW_TEMP' in s:
    print('已打过补丁')
    raise SystemExit(0)

# 1) 新常量
anchor = '#define BATT_POWER_AVG\t\t\t23'
assert anchor in s, 'constants anchor not found'
s = s.replace(anchor, anchor + '''

/* thor 本地补丁：本机固件（SM8450，新 ABI）的属性索引与上游不同。
 * 实测（读 0~39 号索引 + Android 基准对照）：固件在 12 号多了一个属性，
 *   13 = temp(3300 → 33.0℃)          14 = technology(3)
 *   15 = charge_full(4800 → 4.8Ah)   16 = cycle_count(516)
 *   17 = charge_counter(4860000 µAh)
 * 处理方式：只改请求用的索引 + 在回调里归一化回上游语义，不动共享常量。
 */
#define BATT_FW_TEMP\t\t\t13
#define BATT_FW_TECHNOLOGY\t\t14
#define BATT_FW_CHG_FULL\t\t15
#define BATT_FW_CYCLE_COUNT\t\t16
#define BATT_FW_CHG_COUNTER\t\t17''', 1)

# 2) 请求用的 map 改用固件索引
for a, b in [('[POWER_SUPPLY_PROP_TEMP] = BATT_TEMP', '[POWER_SUPPLY_PROP_TEMP] = BATT_FW_TEMP'),
             ('[POWER_SUPPLY_PROP_TECHNOLOGY] = BATT_TECHNOLOGY', '[POWER_SUPPLY_PROP_TECHNOLOGY] = BATT_FW_TECHNOLOGY'),
             ('[POWER_SUPPLY_PROP_CHARGE_COUNTER] =  BATT_CHG_COUNTER', '[POWER_SUPPLY_PROP_CHARGE_COUNTER] =  BATT_FW_CHG_COUNTER'),
             ('[POWER_SUPPLY_PROP_CYCLE_COUNT] = BATT_CYCLE_COUNT', '[POWER_SUPPLY_PROP_CYCLE_COUNT] = BATT_FW_CYCLE_COUNT'),
             ('[POWER_SUPPLY_PROP_CHARGE_FULL] = BATT_CHG_FULL', '[POWER_SUPPLY_PROP_CHARGE_FULL] = BATT_FW_CHG_FULL')]:
    if a in s:
        s = s.replace(a, b, 1)
        print('map 改为固件索引:', b.split('=')[0].strip())
    else:
        print('map 未命中:', a)

# 3) 回调里归一化（SM8350 回调内，取到 property 之后）
anchor2 = '''	case BATTMGR_BAT_PROPERTY_GET:
		property = le32_to_cpu(resp->intval.property);'''
assert anchor2 in s, 'callback anchor not found'
s = s.replace(anchor2, anchor2 + '''

		/* thor: 把本机固件的索引归一化回上游语义，后续 switch 不用改 */
		switch (property) {
		case BATT_FW_TEMP:		property = BATT_TEMP; break;
		case BATT_FW_TECHNOLOGY:	property = BATT_TECHNOLOGY; break;
		case BATT_FW_CHG_FULL:		property = BATT_CHG_FULL; break;
		case BATT_FW_CYCLE_COUNT:	property = BATT_CYCLE_COUNT; break;
		case BATT_FW_CHG_COUNTER:	property = BATT_CHG_COUNTER; break;
		default:
			break;
		}''', 1)
print('回调归一化已加')

# 4) 去掉刷屏打印（保留功能）
for frag in ['\t\tdev_info(battmgr->dev, "thor-batt: send failed %d\\n", ret);\n',
             '\t\tdev_info(battmgr->dev, "thor-batt: ack timeout (len %zu)\\n", len);\n']:
    if frag in s:
        s = s.replace(frag, '')
        print('删除刷屏')
s = s.replace('\t\tdev_info_once(battmgr->dev, "thor-batt: service_up=false, trying anyway\\n");',
              '\t\t/* PDR 在 Gunyah 下可能不 UP，仍然直接请求 */')

open(P, 'w', encoding='utf-8').write(s)
print('完成')