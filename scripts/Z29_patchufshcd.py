#!/usr/bin/env python3
"""修 ufshcd 的时钟设频顺序：
   原来 ufshcd_init_clocks()（在 ufshcd_setup_clocks() 之前）就给时钟 clk_set_rate，
   此时 gcc 的 RCG 还没使能（CMD_ROOT_EN=0），硬件不会清 CMD_UPDATE 位，
   clk_rcg2 超时返回 -EBUSY，ufshcd_pltfrm_init() 直接失败，UFS 永远 deferred。

   改法：init_clocks 只负责拿到 clock 句柄；把设频率挪到 setup_clocks 之后。
"""
import re
import sys

path = sys.argv[1]
src = open(path).read()

# ① 删掉 init_clocks 里那段 set_rate
old_block = """		if (clki->max_freq) {
			ret = clk_set_rate(clki->clk, clki->max_freq);
			if (ret) {
				dev_err(hba->dev, "%s: %s clk set rate(%dHz) failed, %d\\n",
					__func__, clki->name,
					clki->max_freq, ret);
				goto out;
			}
			clki->curr_freq = clki->max_freq;
		}
"""
assert old_block in src, "找不到 init_clocks 里的 set_rate 块"
src = src.replace(old_block, "", 1)

# ② 在 hba_init 里 setup_clocks 之后补一次设频率
old2 = """	err = ufshcd_setup_clocks(hba, true);
	if (err)
		goto out_disable_hba_vreg;

	err = ufshcd_init_vreg(hba);
"""
new2 = """	err = ufshcd_setup_clocks(hba, true);
	if (err)
		goto out_disable_hba_vreg;

	/*
	 * THOR 修改：时钟必须先使能（RCG 的 CMD_ROOT_EN 打开）之后才能安全地
	 * clk_set_rate，否则 clk_rcg2 会因为 CMD_UPDATE 位不清而返回 -EBUSY。
	 * 原来这一步在 ufshcd_init_clocks() 里做，时机太早。
	 */
	err = ufshcd_set_clk_freq(hba, true);
	if (err)
		goto out_disable_clks;

	err = ufshcd_init_vreg(hba);
"""
assert old2 in src, "找不到 hba_init 里的 setup_clocks 块"
src = src.replace(old2, new2, 1)

open(path, 'w').write(src)
print("patched OK")