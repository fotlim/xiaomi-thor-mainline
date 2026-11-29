#!/usr/bin/env python3
"""在 ufs_qcom_init 的每个失败分支前插入带编号的标记：
   dev_err(dev, "THORSTEP %d\\n", N);
这样内核会把「究竟是哪一步失败」用一行固定格式打到日志里，
我们再让 init 把这个编号编码进 panic 时刻，不需要拍照就能读到。
"""
import re
import sys

path = sys.argv[1]
src = open(path).read()

sites = [
    (1, 'err = dev_err_probe(dev, PTR_ERR(host->core_reset),'),
    (3, 'host->generic_phy = devm_phy_get(dev, "ufsphy");'),
    (4, 'err = ufs_qcom_icc_init(host);'),
    (5, 'host->device_reset = devm_gpiod_get_optional(dev, "reset",'),
    (6, 'err = ufs_qcom_init_lane_clks(host);'),
    (7, 'err = ufs_qcom_ice_init(host);'),
    (8, 'err = ufs_qcom_testbus_config(host);'),
]

count = 0
for num, anchor in sites:
    idx = src.find(anchor)
    if idx < 0:
        print(f"!! 找不到锚点 {num}: {anchor}")
        continue
    g = src.find('goto out_variant_clear;', idx)
    if g < 0:
        print(f"!! 锚点 {num} 后面没有 goto")
        continue
    end = g + len('goto out_variant_clear;')
    marker = '{ dev_err(dev, "THORSTEP %d\\n", %d); goto out_variant_clear; }' % (num, num)
    src = src[:g] + marker + src[end:]
    count += 1

open(path, 'w').write(src)
print(f"插入了 {count} 个标记")