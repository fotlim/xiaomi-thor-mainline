#!/usr/bin/env python3
# cleanup_battmgr.py: 清理 battmgr 里的调试代码，保留有用的部分
#   保留：service_up 绕行（PDR 不 UP 时也能读）
#   删除：sweep 函数/触发、rx/ack/notif 刷屏、payload dump
P = '/mnt/f/thor/work/kernels/linux-6.14/drivers/power/supply/qcom_battmgr.c'
s = open(P, encoding='utf-8').read()

# 1) 删除 sweep 函数定义
i = s.find('static void thor_battmgr_sweep(struct qcom_battmgr *battmgr)\n{')
if i >= 0:
    j = s.find('\n}\n', i)
    if j >= 0:
        s = s[:i] + s[j + 3:]
        print('已删除 sweep 定义')

# 2) 删除前置声明
s = s.replace('static void thor_battmgr_sweep(struct qcom_battmgr *battmgr);\n\n', '')
print('已删除前置声明')

# 3) 删除首读触发块
s = s.replace('''	{
		static int calls;

		if (++calls == 3)
			thor_battmgr_sweep(battmgr);
	}

''', '')
s = s.replace('''	{
		static bool swept2;

		if (!swept2) {
			swept2 = true;
			thor_battmgr_sweep(battmgr);
		}
	}

''', '')
print('已删除触发块')

# 4) service_up 绕行里去掉 sweep 调用
s = s.replace('''	if (!battmgr->service_up) {
		static bool swept;

		dev_info_once(battmgr->dev, "thor-batt: service_up=false, trying anyway\\n");
		if (!swept) {
			swept = true;
			thor_battmgr_sweep(battmgr);
		}
	}''', '''	/* thor: PDR 在 Gunyah 下可能一直不 UP，此时仍然尝试直接请求 */
	if (!battmgr->service_up)
		dev_dbg(battmgr->dev, "service_up=false, trying anyway\\n");''')
print('已清理 service_up 分支')

# 5) 删除 payload dump 分支（恢复原样，但保留一次 0x50 提示）
i = s.find('		/* thor: 新固件在通知里带载荷，先 dump 出来分析 */')
if i >= 0:
    j = s.find('		return;\n	}\n', i)
    if j >= 0:
        s = s[:i] + s[j + len('		return;\n	}\n'):]
        print('已删除 payload dump')

open(P, 'w', encoding='utf-8').write(s)
print('清理完成')