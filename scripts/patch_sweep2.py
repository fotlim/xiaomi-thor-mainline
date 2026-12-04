#!/usr/bin/env python3
# patch_sweep2.py: 强制在 qcom_battmgr_bat_get_property 里（service_up 检查之前）插一次扫描
P = '/mnt/f/thor/work/kernels/linux-6.14/drivers/power/supply/qcom_battmgr.c'
s = open(P, encoding='utf-8').read()
key = 'static int qcom_battmgr_bat_get_property(struct power_supply *psy,'
i = s.find(key)
assert i >= 0, 'function not found'
j = s.find('\n\tint ret;\n', i)
assert j >= 0, 'int ret not found'
j += len('\n\tint ret;\n')
block = """
	{
		static bool swept2;

		if (!swept2) {
			swept2 = true;
			thor_battmgr_sweep(battmgr);
		}
	}
"""
if 'swept2' not in s:
    s = s[:j] + block + s[j:]
    open(P, 'w', encoding='utf-8').write(s)
    print('已强制插入首读扫描')
else:
    print('已有 swept2')