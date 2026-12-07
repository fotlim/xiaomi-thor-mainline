p = '/var/tmp/kbuild/sound/soc/codecs/cs35l41-lib.c'
s = open(p).read()
a = 'unsigned int dbg_pll, dbg_glb, dbg_raw1, dbg_raw2;'
b = 'unsigned int dbg_pll, dbg_glb, dbg_pwr1, dbg_raw1, dbg_raw2, dbg_st1;'
assert a in s
s = s.replace(a, b, 1)

a = '''\t\t\tregmap_read(regmap, CS35L41_PLL_CLK_CTRL, &dbg_pll);
\t\t\tregmap_read(regmap, CS35L41_GLOBAL_CLK_CTRL, &dbg_glb);
\t\t\tregmap_read(regmap, CS35L41_IRQ1_RAW_STATUS1, &dbg_raw1);
\t\t\tregmap_read(regmap, CS35L41_IRQ1_RAW_STATUS2, &dbg_raw2);
\t\t\tdev_err(dev, "Enable(%d) failed: %d pll=0x%x glb=0x%x raw1=0x%x raw2=0x%x\\n",
\t\t\t\tenable, ret, dbg_pll, dbg_glb, dbg_raw1, dbg_raw2);
'''
b = '''\t\t\tregmap_read(regmap, CS35L41_PLL_CLK_CTRL, &dbg_pll);
\t\t\tregmap_read(regmap, CS35L41_GLOBAL_CLK_CTRL, &dbg_glb);
\t\t\tregmap_read(regmap, CS35L41_PWR_CTRL1, &dbg_pwr1);
\t\t\tregmap_read(regmap, CS35L41_IRQ1_RAW_STATUS1, &dbg_raw1);
\t\t\tregmap_read(regmap, CS35L41_IRQ1_RAW_STATUS2, &dbg_raw2);
\t\t\tregmap_read(regmap, CS35L41_IRQ1_STATUS1, &dbg_st1);
\t\t\tdev_err(dev, "PUP dump: b_type=%d pll=0x%x glb=0x%x pwr1=0x%x raw1=0x%x raw2=0x%x st1=0x%x\\n",
\t\t\t\tb_type, dbg_pll, dbg_glb, dbg_pwr1, dbg_raw1, dbg_raw2, dbg_st1);
'''
assert a in s
s = s.replace(a, b, 1)

a = '''\t\tret = regmap_read_poll_timeout(regmap, CS35L41_IRQ1_STATUS1,
\t\t\t\t\tint_status, int_status & pup_pdn_mask,
\t\t\t\t\t1000, 500000);
\t\tif (ret)
\t\t\tdev_err(dev, "Enable(%d) failed: %d\\n", enable, ret);
'''
b = '''\t\tret = regmap_read_poll_timeout(regmap, CS35L41_IRQ1_STATUS1,
\t\t\t\t\tint_status, int_status & pup_pdn_mask,
\t\t\t\t\t1000, 500000);
\t\tif (ret) {
\t\t\tregmap_read(regmap, CS35L41_PLL_CLK_CTRL, &dbg_pll);
\t\t\tregmap_read(regmap, CS35L41_GLOBAL_CLK_CTRL, &dbg_glb);
\t\t\tregmap_read(regmap, CS35L41_PWR_CTRL1, &dbg_pwr1);
\t\t\tregmap_read(regmap, CS35L41_IRQ1_RAW_STATUS1, &dbg_raw1);
\t\t\tregmap_read(regmap, CS35L41_IRQ1_RAW_STATUS2, &dbg_raw2);
\t\t\tregmap_read(regmap, CS35L41_IRQ1_STATUS1, &dbg_st1);
\t\t\tdev_err(dev, "PUP dump: b_type=%d pll=0x%x glb=0x%x pwr1=0x%x raw1=0x%x raw2=0x%x st1=0x%x\\n",
\t\t\t\tb_type, dbg_pll, dbg_glb, dbg_pwr1, dbg_raw1, dbg_raw2, dbg_st1);
\t\t}
'''
assert a in s
s = s.replace(a, b, 1)
open(p, 'w').write(s)
print('pup dump both branches')
