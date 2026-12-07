p = '/var/tmp/kbuild/sound/soc/codecs/cs35l41-lib.c'
s = open(p).read()
a = '''	int ret;
	unsigned int gpio1_func, pad_control, pwr_ctrl1, pwr_ctrl3, int_status, pup_pdn_mask;
	unsigned int pwr_ctl1_val;
'''
b = '''	int ret;
	unsigned int gpio1_func, pad_control, pwr_ctrl1, pwr_ctrl3, int_status, pup_pdn_mask;
	unsigned int pwr_ctl1_val;
	unsigned int dbg_pll, dbg_glb, dbg_raw1, dbg_raw2;
'''
assert a in s
s = s.replace(a, b, 1)
a = '''		if (ret)
			dev_err(dev, "Enable(%d) failed: %d\\n", enable, ret);

		/* Clear PUP/PDN status */
'''
b = '''		if (ret) {
			regmap_read(regmap, CS35L41_PLL_CLK_CTRL, &dbg_pll);
			regmap_read(regmap, CS35L41_GLOBAL_CLK_CTRL, &dbg_glb);
			regmap_read(regmap, CS35L41_IRQ1_RAW_STATUS1, &dbg_raw1);
			regmap_read(regmap, CS35L41_IRQ1_RAW_STATUS2, &dbg_raw2);
			dev_err(dev, "Enable(%d) failed: %d pll=0x%x glb=0x%x raw1=0x%x raw2=0x%x\\n",
				enable, ret, dbg_pll, dbg_glb, dbg_raw1, dbg_raw2);
		}

		/* Clear PUP/PDN status */
'''
assert a in s
s = s.replace(a, b, 1)
open(p, 'w').write(s)
print('cs35 reg dump added')
