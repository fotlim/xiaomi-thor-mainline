#!/usr/bin/env python3
"""Port the THOR ufshcd clock-ordering fix onto linux-6.14.

Problem: ufshcd_init_clocks() calls clk_set_rate(clki->max_freq) BEFORE
ufshcd_setup_clocks() has enabled the clock roots.  On this SoC the RCG's
CMD_UPDATE never clears while the root is off, so clk_rcg2::update_config()
times out (500 us) and returns -EBUSY, which aborts ufshcd_pltfrm_init().

Fix (same as the one already applied in the linux-next tree):
  1. drop the clk_set_rate(max_freq) block from ufshcd_init_clocks()
  2. after ufshcd_setup_clocks(hba, true) in ufshcd_hba_init(), call
     ufshcd_set_clk_freq(hba, true)
"""
import sys, re

PATH = '/mnt/f/thor/work/kernels/linux-6.14/drivers/ufs/core/ufshcd.c'

OLD_BLOCK = '''		if (clki->max_freq) {
			ret = clk_set_rate(clki->clk, clki->max_freq);
			if (ret) {
				dev_err(hba->dev, "%s: %s clk set rate(%dHz) failed, %d\\n",
					__func__, clki->name,
					clki->max_freq, ret);
				goto out;
			}
			clki->curr_freq = clki->max_freq;
		}
'''

ANCHOR = '''	err = ufshcd_setup_clocks(hba, true);
	if (err)
		goto out_disable_hba_vreg;

	err = ufshcd_init_vreg(hba);'''

INSERT = '''	err = ufshcd_setup_clocks(hba, true);
	if (err)
		goto out_disable_hba_vreg;

	/*
	 * THOR: the clock roots must be enabled (RCG CMD_ROOT_EN) before any
	 * clk_set_rate(), otherwise clk_rcg2::update_config() never sees
	 * CMD_UPDATE clear out and fails with -EBUSY.  This used to happen too
	 * early inside ufshcd_init_clocks().
	 */
	err = ufshcd_set_clk_freq(hba, true);
	if (err)
		goto out_disable_clks;

	err = ufshcd_init_vreg(hba);'''


def main():
    s = open(PATH).read()
    changed = 0

    if OLD_BLOCK in s:
        s = s.replace(OLD_BLOCK, '')
        changed += 1
        print('  removed clk_set_rate block from ufshcd_init_clocks()')
    else:
        print('  clk_set_rate block NOT found (already removed?)')

    if INSERT in s:
        print('  set_clk_freq insert already present')
    elif ANCHOR in s:
        s = s.replace(ANCHOR, INSERT, 1)
        changed += 1
        print('  inserted ufshcd_set_clk_freq(hba, true) after setup_clocks')
    else:
        print('  ANCHOR not found -- cannot insert')
        return 1

    if changed:
        open(PATH, 'w').write(s)
        print('  file updated:', PATH)
    return 0


sys.exit(main())