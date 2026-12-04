#!/usr/bin/env python3
# final_cleanup_batt.py: 去掉所有扫描/调试代码，恢复干净版本（保留 service_up 绕行）
P = '/mnt/f/thor/work/kernels/linux-6.14/drivers/power/supply/qcom_battmgr.c'
s = open(P, encoding='utf-8').read()

# 1) 删除 sweep 函数定义（含其注释头）
i = s.find('/* thor: 把 0~39 号属性索引的扫描结果暴露到')
if i >= 0:
    k = s.find('static void thor_battmgr_sweep(struct qcom_battmgr *battmgr)\n{', i)
    j = s.find('\n}\n', s.find('thor-sw: %s', k) if 'thor-sw: %s' in s[k:] else k)
    # 用更稳的办法：从函数头到其后第一个 "\n}\n" 的最后一次匹配
    end = s.find('\n}\n', s.find('\twhile (off < total)', k))
    end += 3
    s = s[:i] + s[end:]
    print('已删除 sweep 函数')
else:
    # 也许注释头被改过，尝试直接找函数
    k = s.find('static void thor_battmgr_sweep(struct qcom_battmgr *battmgr)\n{')
    if k >= 0:
        end = s.find('\n}\n', s.find('\twhile (off < total)', k))
        if end > 0:
            s = s[:k] + s[end + 3:]
            print('已删除 sweep 函数(直接定位)')

# 2) 删除前置声明
s = s.replace('static void thor_battmgr_sweep(struct qcom_battmgr *battmgr);\n\n', '')

# 3) 删除触发块
import re
s = re.sub(r'\t/\* thor: 只在我手动读 capacity[^\n]*\n'
           r'\tif \(psp == POWER_SUPPLY_PROP_CAPACITY && time_after\(jiffies, 20 \* HZ\)\)\n'
           r'\t\tthor_battmgr_sweep\(battmgr\);\n', '', s)
s = s.replace('\tthor_battmgr_sweep(battmgr);\n', '')

# 4) 删除 module param 与缓冲
s = re.sub(r'static char thor_sweep_buf\[1280\];\n', '', s)
s = re.sub(r'static int thor_sweep_len;\n', '', s)
s = re.sub(r'module_param_string\(thor_sweep[^;]*\);\n', '', s)

open(P, 'w', encoding='utf-8').write(s)
print('sweep 残留:', s.count('thor_sweep'), ' thor-sw 残留:', s.count('thor-sw:'))
print('完成')