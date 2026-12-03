#!/usr/bin/env python3
# add_tpg_knob.py: 加 thor,test-pattern 开关，让 DSI 输出内部测试图案（彩色条纹）
# 用途：判断 "DSI→面板" 这段是否通畅（不经过 DPU/DSC）
K = '/mnt/f/thor/work/kernels/linux-6.14'
P = K + '/drivers/gpu/drm/msm/dsi/dsi_host.c'
s = open(P, encoding='utf-8').read()

# 1) 全局开关
o1 = 'int thor_dsc_mode = -1;'
n1 = '''int thor_dsc_mode = -1;
/* thor 调试：DSI 内部测试图案（来自 DT thor,test-pattern）*/
static int thor_test_pattern;'''
assert o1 in s
s = s.replace(o1, n1, 1)

# 2) parse_dt 里读
o2 = '''		if (!of_property_read_u32(dev->of_node, "thor,dsc-mode", &tv)) {
			thor_dsc_mode = (int)tv;
			pr_info("thor-dsc-mode: DT value = %d\\n", thor_dsc_mode);
		}'''
n2 = '''		if (!of_property_read_u32(dev->of_node, "thor,dsc-mode", &tv)) {
			thor_dsc_mode = (int)tv;
			pr_info("thor-dsc-mode: DT value = %d\\n", thor_dsc_mode);
		}
		if (of_property_read_bool(dev->of_node, "thor,test-pattern")) {
			thor_test_pattern = 1;
			pr_info("thor-tpg: test pattern enabled by DT\\n");
		}'''
assert o2 in s
s = s.replace(o2, n2, 1)

# 3) dsi_ctrl_enable 末尾启用
o3 = '''	DBG("DSI controller enabled");'''
alt = None
if o3 not in s:
    # 找 dsi_ctrl_enable 的结尾（写 CTRL 之后）
    import re
    m = re.search(r'static void dsi_ctrl_enable\(.*?\n\}\n', s, re.S)
    assert m, 'dsi_ctrl_enable not found'
    body = m.group(0)
    new_body = body[:-2] + '''
	if (thor_test_pattern) {
		pr_info("thor-tpg: enabling DSI internal test pattern\\n");
		msm_dsi_host_test_pattern_en(&msm_host->base);
	}
}
'''
    s = s.replace(body, new_body, 1)
else:
    s = s.replace(o3, '''	if (thor_test_pattern) {
		pr_info("thor-tpg: enabling DSI internal test pattern\\n");
		msm_dsi_host_test_pattern_en(&msm_host->base);
	}
	DBG("DSI controller enabled");''', 1)

open(P, 'w', encoding='utf-8').write(s)
print('dsi_host.c: 加了 thor,test-pattern 开关')
