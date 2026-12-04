#!/usr/bin/env python3
# trigger_sweep3.py: 在 bаt_get_property 成功读到值之后触发一次索引扫描
P = '/mnt/f/thor/work/kernels/linux-6.14/drivers/power/supply/qcom_battmgr.c'
s = open(P, encoding='utf-8').read()

old = """	if (battmgr->variant == QCOM_BATTMGR_SC8280XP)
		ret = qcom_battmgr_bat_sc8280xp_update(battmgr, psp);
	else
		ret = qcom_battmgr_bat_sm8350_update(battmgr, psp);
	if (ret < 0)
		return ret;
"""
new = """	if (battmgr->variant == QCOM_BATTMGR_SC8280XP)
		ret = qcom_battmgr_bat_sc8280xp_update(battmgr, psp);
	else
		ret = qcom_battmgr_bat_sm8350_update(battmgr, psp);
	if (ret < 0)
		return ret;

	{
		static bool done3;

		if (!done3) {
			done3 = true;
			thor_battmgr_sweep2(battmgr);
		}
	}
"""
assert old in s, 'anchor not found'
if 'done3' not in s:
    s = s.replace(old, new, 1)
    # 前置声明
    s = s.replace('static int qcom_battmgr_request_property(struct qcom_battmgr *battmgr, int opcode,',
                  'static void thor_battmgr_sweep2(struct qcom_battmgr *battmgr);\n\n'
                  'static int qcom_battmgr_request_property(struct qcom_battmgr *battmgr, int opcode,', 1)
    open(P, 'w', encoding='utf-8').write(s)
    print('已插入成功读后触发 + 前置声明')
else:
    print('已存在 done3')