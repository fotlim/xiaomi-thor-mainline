p = '/var/tmp/kbuild/sound/soc/qcom/qdsp6/q6prm.h'
s = open(p).read()
anchor = '#define Q6PRM_LPASS_CLK_ID_TER_MI2S_EBIT                          0x105\n'
assert anchor in s
s = s.replace(anchor, anchor + '\n/* Clock ID for Tertiary TDM IBIT */\n#define Q6PRM_LPASS_CLK_ID_TER_TDM_IBIT                          0x204\n', 1)
open(p, 'w').write(s)
print('q6prm header tdm')

p = '/var/tmp/kbuild/sound/soc/qcom/qdsp6/q6prm-clocks.c'
s = open(p).read()
anchor = '\tQ6PRM_CLK(LPASS_CLK_ID_TER_MI2S_EBIT),\n'
assert anchor in s
s = s.replace(anchor, anchor + '\tQ6PRM_CLK(LPASS_CLK_ID_TER_TDM_IBIT),\n', 1)
open(p, 'w').write(s)
print('q6prm clocks tdm')

p = '/var/tmp/kbuild/sound/soc/qcom/sc8280xp.c'
s = open(p).read()
a = '''\t\tif (!IS_ERR(clk)) {
\t\t\tret = clk_prepare_enable(clk);
\t\t\tdev_info(rtd->dev, "tdm_ibit clk enable ret=%d\\n", ret);
\t\t\tclk_put(clk);
\t\t} else {
\t\t\tdev_info(rtd->dev, "tdm_ibit clk missing\\n");
\t\t}
'''
b = '''\t\tif (!IS_ERR(clk)) {
\t\t\tret = clk_set_rate(clk, 6144000);
\t\t\tdev_info(rtd->dev, "tdm_ibit set_rate ret=%d\\n", ret);
\t\t\tif (!ret) {
\t\t\t\tret = clk_prepare_enable(clk);
\t\t\t\tdev_info(rtd->dev, "tdm_ibit enable ret=%d\\n", ret);
\t\t\t}
\t\t\tclk_put(clk);
\t\t} else {
\t\t\tdev_info(rtd->dev, "tdm_ibit clk missing\\n");
\t\t}
'''
assert a in s
s = s.replace(a, b, 1)
open(p, 'w').write(s)
print('machine clk rate')
