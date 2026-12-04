#!/usr/bin/env python3
# patch_sweep_trigger.py: 在 qcom_battmgr_bat_get_property 开头触发一次属性索引扫描
P = '/mnt/f/thor/work/kernels/linux-6.14/drivers/power/supply/qcom_battmgr.c'
s = open(P, encoding='utf-8').read()

old = """static int qcom_battmgr_bat_get_property(struct power_supply *psy,
					 enum power_supply_property psp,
					 union power_supply_propval *val)
{
	struct qcom_battmgr *battmgr = power_supply_get_drvdata(psy);
	enum qcom_battmgr_unit unit = battmgr->unit;
	int ret;
"""
new = old + """
	{
		static bool swept;

		if (!swept) {
			swept = true;
			thor_battmgr_sweep(battmgr);
		}
	}
"""
assert old in s, 'anchor not found'
if 'thor_battmgr_sweep(battmgr);\n\t\t}\n\t}' not in s:
    s = s.replace(old, new, 1)
    open(P, 'w', encoding='utf-8').write(s)
    print('已插入首读触发')
else:
    print('已存在')