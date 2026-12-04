#!/usr/bin/env python3
# pdr_debug.py: 给 PDR/servreg 加定位打印
P = '/mnt/f/thor/work/kernels/linux-6.14/drivers/soc/qcom/pdr_interface.c'
s = open(P, encoding='utf-8').read()

def ins(anchor, text, once=True):
    global s
    if text.strip() in s:
        return False
    if anchor not in s:
        print('anchor miss:', anchor[:40])
        return False
    s = s.replace(anchor, anchor + text, 1)
    return True

# 1) locator 找到
if ins('''	pdr->locator_init_complete = true;
	mutex_unlock(&pdr->lock);
''', '''
	pr_info("thor-pdr: locator service found node=%d port=%d\\n",
		svc->node, svc->port);
'''):
    print('locator 打印已加')

# 2) notifier 找到
if ins('''			pds->service_connected = true;
			pds->need_notifier_register = true;''', '''
			pr_info("thor-pdr: notifier found svc=%u inst=%u name=%s\\n",
				svc->service, svc->instance, pds->service_name);''') is False:
    pass
else:
    print('notifier 打印已加')

# 3) lookup 失败
i = s.find('static void pdr_notify_lookup_failure(')
if i >= 0 and 'thor-pdr: lookup failure' not in s:
    j = s.find('{', i) + 1
    s = s[:j] + '\n\tpr_info("thor-pdr: lookup failure svc=%u inst=%u\\n",\n\t\tpds->service, pds->instance);\n' + s[j:]
    print('failure 打印已加')

open(P, 'w', encoding='utf-8').write(s)
print('done')