#!/usr/bin/env python3
# trigger_sweep_late.py: 让扫描只在"手动读 capacity 且开机 >20s"时触发，并清掉刷屏
P = '/mnt/f/thor/work/kernels/linux-6.14/drivers/power/supply/qcom_battmgr.c'
s = open(P, encoding='utf-8').read()

# 1) 触发条件：只在 capacity + 开机 >20s
old = """	thor_battmgr_sweep(battmgr);
"""
new = """	/* thor: 只在我手动读 capacity 且开机满 20 秒后扫一次（太早扫会被日志环冲掉） */
	if (psp == POWER_SUPPLY_PROP_CAPACITY && time_after(jiffies, 20 * HZ))
		thor_battmgr_sweep(battmgr);
"""
if old in s and 'time_after(jiffies' not in s:
    s = s.replace(old, new, 1)
    print('触发条件已加')

# 2) 清掉刷屏的 send/ack/timeout 打印
for frag in ['\t\tdev_info(battmgr->dev, "thor-batt: send failed %d\\n", ret);\n',
             '\t\tdev_info(battmgr->dev, "thor-batt: ack timeout (len %zu)\\n", len);\n',
             '\tdev_info(battmgr->dev, "thor-batt: ack err=%d\\n", battmgr->error);\n']:
    if frag in s:
        s = s.replace(frag, '')
        print('已删刷屏:', frag.strip()[:40])

# 3) 清掉 4 处 static bool swept + dev_info_once
import re
pat = re.compile(r'\tif \(!battmgr->service_up\) \{\n\t\tstatic bool swept;\n\n'
                 r'\t\tdev_info_once\(battmgr->dev, "thor-batt: service_up=false, trying anyway\\n"\);\n\t\}')
s2, n = pat.subn('\t/* thor: PDR 在 Gunyah 下可能不 UP，此时仍尝试直接请求 */\n'
                 '\tif (!battmgr->service_up)\n\t\tdev_dbg(battmgr->dev, "service_up=false\\n");', s)
print('清理 service_up 块:', n)
s = s2

open(P, 'w', encoding='utf-8').write(s)
print('完成')