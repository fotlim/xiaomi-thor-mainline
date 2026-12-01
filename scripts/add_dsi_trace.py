#!/usr/bin/env python3
# add_dsi_trace.py: 在 DSI 的 enable/disable 链路上加 pr_info，看清楚谁把 CTRL.ENABLE 关了
K = '/mnt/f/thor/work/kernels/linux-6.14'

# ---------- dsi_host.c ----------
P = K + '/drivers/gpu/drm/msm/dsi/dsi_host.c'
s = open(P, encoding='utf-8').read()

# 1) dsi_ctrl_enable 末尾的 CTRL 写入之后打印
old = '''	dsi_write(msm_host, REG_DSI_CTRL, data);
'''
cnt = s.count(old)
assert cnt >= 1, 'ctrl write anchor'
s = s.replace(old, old + '''	pr_info("thor-dsi: ctrl_enable CTRL=%08x LANE_STATUS=%08x\\n",
		dsi_read(msm_host, REG_DSI_CTRL),
		dsi_read(msm_host, REG_DSI_LANE_STATUS));
''', 1)

# 2) msm_dsi_host_power_on 入口
old2 = '''	int ret = 0;

	mutex_lock(&msm_host->dev_mutex);
	if (msm_host->power_on) {
		DBG("dsi host already on");'''
new2 = '''	int ret = 0;

	pr_info("thor-dsi: power_on enter (power_on=%d)\\n", msm_host->power_on);
	mutex_lock(&msm_host->dev_mutex);
	if (msm_host->power_on) {
		DBG("dsi host already on");'''
assert old2 in s, 'power_on anchor'
s = s.replace(old2, new2, 1)

# 3) power_off 入口（找函数定义）
import re
m = re.search(r'int msm_dsi_host_power_off\(struct mipi_dsi_host \*host\)\n\{\n', s)
assert m, 'power_off anchor'
s = s[:m.end()] + '\tpr_info("thor-dsi: power_off enter\\n");\n' + s[m.end():]

# 4) 运行时 enable/disable（1061/1079 附近）
old4 = '''		dsi_write(msm_host, REG_DSI_CTRL, ctrl & ~DSI_CTRL_ENABLE);'''
if old4 in s:
    s = s.replace(old4, old4 + '''
		pr_info("thor-dsi: pm_ctrl disable CTRL=%08x\\n", dsi_read(msm_host, REG_DSI_CTRL));''', 1)
old5 = '''		dsi_write(msm_host, REG_DSI_CTRL, ctrl);'''
if old5 in s:
    s = s.replace(old5, old5 + '''
		pr_info("thor-dsi: pm_ctrl enable CTRL=%08x\\n", dsi_read(msm_host, REG_DSI_CTRL));''', 1)

open(P, 'w', encoding='utf-8').write(s)
print('dsi_host.c: 加好 trace')

# ---------- dsi_manager.c ----------
P2 = K + '/drivers/gpu/drm/msm/dsi/dsi_manager.c'
s = open(P2, encoding='utf-8').read()
pairs = [
    ('static int dsi_mgr_bridge_power_on(struct drm_bridge *bridge)\n{\n',
     '\tpr_info("thor-dsi-mgr: bridge_power_on\\n");\n'),
    ('static void dsi_mgr_bridge_power_off(struct drm_bridge *bridge)\n{\n',
     '\tpr_info("thor-dsi-mgr: bridge_power_off\\n");\n'),
    ('static void dsi_mgr_bridge_pre_enable(struct drm_bridge *bridge)\n{\n',
     '\tpr_info("thor-dsi-mgr: bridge_pre_enable\\n");\n'),
    ('static void dsi_mgr_bridge_post_disable(struct drm_bridge *bridge)\n{\n',
     '\tpr_info("thor-dsi-mgr: bridge_post_disable\\n");\n'),
]
for a, b in pairs:
    assert a in s, 'mgr anchor: ' + a[:50]
    s = s.replace(a, a + b, 1)
open(P2, 'w', encoding='utf-8').write(s)
print('dsi_manager.c: 加好 trace')
