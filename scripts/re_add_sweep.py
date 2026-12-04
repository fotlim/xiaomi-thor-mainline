#!/usr/bin/env python3
# re_add_sweep.py: 重新加入"延迟触发的索引扫描"，输出用 printk（一次 7 行）
P = '/mnt/f/thor/work/kernels/linux-6.14/drivers/power/supply/qcom_battmgr.c'
s = open(P, encoding='utf-8').read()

if 'thor_battmgr_sweep' in s:
    print('已存在，跳过')
    raise SystemExit(0)

# 1) 函数定义：放在 qcom_battmgr_request_property 之后
key = 'static int qcom_battmgr_request_property(struct qcom_battmgr *battmgr, int opcode,'
i = s.find(key)
assert i >= 0, 'request_property not found'
j = s.find('\n}\n', i) + 3

func = '''
/* thor: 一次性扫描 0~39 号固件属性索引，用 printk 输出（结果用于重建 prop_map） */
static char thor_sw_buf[1200];
static int thor_sw_len;

static void thor_battmgr_sweep(struct qcom_battmgr *battmgr)
{
	char part[200];
	int i, ret, off, total;

	if (thor_sw_len)
		return;
	thor_sw_len = 1;
	for (i = 0; i < 40; i++) {
		mutex_lock(&battmgr->lock);
		ret = qcom_battmgr_request_property(battmgr, BATTMGR_BAT_PROPERTY_GET, i, 0);
		mutex_unlock(&battmgr->lock);
		thor_sw_len += scnprintf(thor_sw_buf + thor_sw_len - 1,
					 sizeof(thor_sw_buf) - thor_sw_len + 1,
					 ret ? "%d:x " : "%d:%u ", i, ret ? 0 : battmgr->thor_last);
	}
	total = (int)strlen(thor_sw_buf);
	for (off = 0; off < total; off += 190) {
		int n = total - off > 190 ? 190 : total - off;

		memcpy(part, thor_sw_buf + off, n);
		part[n] = 0;
		printk(KERN_ERR "thor-sw: %s\\n", part);
	}
}
'''
s = s[:j] + func + s[j:]

# 2) 前置声明
s = s.replace('static int qcom_battmgr_request(struct qcom_battmgr *battmgr, void *data, size_t len)',
              'static void thor_battmgr_sweep(struct qcom_battmgr *battmgr);\n\n'
              'static int qcom_battmgr_request(struct qcom_battmgr *battmgr, void *data, size_t len)', 1)

# 3) 触发：成功后 + 只在 capacity + 开机 >20s
old = """	if (battmgr->variant == QCOM_BATTMGR_SC8280XP)
		ret = qcom_battmgr_bat_sc8280xp_update(battmgr, psp);
	else
		ret = qcom_battmgr_bat_sm8350_update(battmgr, psp);
	if (ret < 0)
		return ret;
"""
new = old + """
	if (psp == POWER_SUPPLY_PROP_CAPACITY && time_after(jiffies, 20 * HZ))
		thor_battmgr_sweep(battmgr);
"""
assert old in s, 'trigger anchor not found'
s = s.replace(old, new, 1)

open(P, 'w', encoding='utf-8').write(s)
print('已加扫描（延迟触发 + printk）')