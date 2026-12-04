#!/usr/bin/env python3
# sweep_to_sysfs.py: 把属性索引扫描结果写进 module param，用 sysfs 读（绕开日志环）
P = '/mnt/f/thor/work/kernels/linux-6.14/drivers/power/supply/qcom_battmgr.c'
s = open(P, encoding='utf-8').read()

if 'thor_sweep_buf' in s:
    print('已存在')
    raise SystemExit(0)

# 1) 缓冲 + module param（放在 struct 定义之前）
anchor = 'static int qcom_battmgr_request_property(struct qcom_battmgr *battmgr, int opcode,'
decl = '''/* thor: 把 0~39 号属性索引的扫描结果暴露到
 * /sys/module/qcom_battmgr/parameters/thor_sweep
 * （日志环只有 16KB，容易把结果冲掉）
 */
static char thor_sweep_buf[1280];
static int thor_sweep_len;
module_param_string(thor_sweep, thor_sweep_buf, sizeof(thor_sweep_buf), 0444);

static void thor_battmgr_sweep(struct qcom_battmgr *battmgr)
{
	int i, ret;

	if (thor_sweep_len)
		return;	/* 只扫一次 */

	thor_sweep_len = 1;
	thor_sweep_buf[0] = 0;
	for (i = 0; i < 40; i++) {
		mutex_lock(&battmgr->lock);
		ret = qcom_battmgr_request_property(battmgr, BATTMGR_BAT_PROPERTY_GET, i, 0);
		mutex_unlock(&battmgr->lock);
		thor_sweep_len += scnprintf(thor_sweep_buf + thor_sweep_len - 1,
					    sizeof(thor_sweep_buf) - thor_sweep_len + 1,
					    ret ? "%d:x " : "%d:%u ",
					    i, ret ? 0 : battmgr->thor_last);
	}
}

'''
assert anchor in s
s = s.replace(anchor, decl + anchor, 1)

# 2) 成功读到值之后触发一次
old = """	if (battmgr->variant == QCOM_BATTMGR_SC8280XP)
		ret = qcom_battmgr_bat_sc8280xp_update(battmgr, psp);
	else
		ret = qcom_battmgr_bat_sm8350_update(battmgr, psp);
	if (ret < 0)
		return ret;
"""
new = old + """
	thor_battmgr_sweep(battmgr);
"""
assert old in s
s = s.replace(old, new, 1)

open(P, 'w', encoding='utf-8').write(s)
print('已加上 sysfs 扫描参数与触发')