#!/usr/bin/env python3
# fix_sweep_pos.py: 把 thor_battmgr_sweep 移到 request_property 之后，并清理残留
P = '/mnt/f/thor/work/kernels/linux-6.14/drivers/power/supply/qcom_battmgr.c'
s = open(P, encoding='utf-8').read()

# 1) 摘掉现有 sweep 定义（含其前面的注释块）
start = s.find('/* thor: 把 0~39 号属性索引的扫描结果暴露到')
if start < 0:
    print('没找到 sweep 定义，跳过')
else:
    end = s.find('\n}\n', s.find('static void thor_battmgr_sweep(struct qcom_battmgr *battmgr)\n{', start))
    end += 3
    block = s[start:end]
    s = s[:start] + s[end:]
    print('已摘除 sweep 块', len(block), '字节')

    # 2) 放到 qcom_battmgr_request_property 定义之后
    key = 'static int qcom_battmgr_request_property(struct qcom_battmgr *battmgr, int opcode,'
    i = s.find(key)
    assert i >= 0, 'request_property 未找到'
    j = s.find('\n}\n', i)
    assert j >= 0
    j += 3
    s = s[:j] + block + s[j:]
    print('已重新插入到 request_property 之后')

    # 3) 在 struct qcom_battmgr 定义之后加前置声明（供 get_property 调用）
    anchor = 'static int qcom_battmgr_request(struct qcom_battmgr *battmgr, void *data, size_t len)'
    k = s.find(anchor)
    if k >= 0:
        s = s[:k] + 'static void thor_battmgr_sweep(struct qcom_battmgr *battmgr);\n\n' + s[k:]
        print('已加前置声明')

# 4) 清理 4 处遗留的 static bool swept 与 dev_info_once 块
old_block = '''	if (!battmgr->service_up) {
		static bool swept;

		dev_info_once(battmgr->dev, "thor-batt: service_up=false, trying anyway\\n");
	}'''
cnt = s.count(old_block)
s = s.replace(old_block, '''	/* thor: PDR 在 Gunyah 下可能一直不 UP，此时仍然尝试直接请求 */
	if (!battmgr->service_up)
		dev_dbg(battmgr->dev, "service_up=false\\n");''')
print('清理 service_up 块:', cnt)

open(P, 'w', encoding='utf-8').write(s)
print('完成')