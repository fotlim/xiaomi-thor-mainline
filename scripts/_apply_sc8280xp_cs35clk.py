p = '/mnt/f/thor/work/dts-mainline/scripts/ZR33_audio_card.sh'
s = open(p).read()
s = s.replace('clocks = <&q6prmcc 77 1>;', 'clocks = <&q6prmcc 5 1>;')
open(p, 'w').write(s)
print('dts clock 5 1')

p = '/var/tmp/kbuild/sound/soc/qcom/sc8280xp.c'
s = open(p).read()
if '#include <sound/cs35l41.h>' not in s:
    s = s.replace('#include <sound/pcm.h>\n', '#include <sound/pcm.h>\n#include <sound/cs35l41.h>\n', 1)
a = '''\tcase TERTIARY_TDM_RX_0:
\t{
\t\tstruct snd_soc_dai *codec_dai = snd_soc_rtd_to_codec(rtd, 0);
\t\tunsigned int fmt = SND_SOC_DAIFMT_DSP_A | SND_SOC_DAIFMT_NB_NF |
\t\t\t\t   SND_SOC_DAIFMT_BP_FP;

\t\tdev_info(rtd->dev, "TDM init: set_fmt cpu/codec\\n");
\t\tsnd_soc_dai_set_fmt(cpu_dai, fmt);
\t\tsnd_soc_dai_set_fmt(codec_dai, fmt);
\t\tbreak;
\t}
'''
b = '''\tcase TERTIARY_TDM_RX_0:
\t{
\t\tstruct snd_soc_dai *codec_dai;
\t\tunsigned int cpu_fmt = SND_SOC_DAIFMT_DSP_A | SND_SOC_DAIFMT_NB_NF |
\t\t\t\t       SND_SOC_DAIFMT_BP_FP;
\t\tunsigned int codec_fmt = SND_SOC_DAIFMT_DSP_A | SND_SOC_DAIFMT_CBC_CFC;
\t\tint i;

\t\tdev_info(rtd->dev, "TDM init: set_fmt cpu=0x%x codec=0x%x\\n",
\t\t\t cpu_fmt, codec_fmt);
\t\tsnd_soc_dai_set_fmt(cpu_dai, cpu_fmt);
\t\tfor_each_rtd_codec_dais(rtd, i, codec_dai)
\t\t\tsnd_soc_dai_set_fmt(codec_dai, codec_fmt);
\t\tbreak;
\t}
'''
assert a in s, 'fmt case anchor'
s = s.replace(a, b, 1)
a = '''\tif (cpu_dai->id == TERTIARY_TDM_RX_0) {
\t\tstruct clk *clk = clk_get(rtd->card->dev, "tdm_ibit");
\t\tint ret = 0;

\t\tif (!IS_ERR(clk)) {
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
\t}
'''
b = '''\tif (cpu_dai->id == TERTIARY_TDM_RX_0) {
\t\tstruct clk *clk = clk_get(rtd->card->dev, "tdm_ibit");
\t\tstruct snd_soc_dai *codec_dai;
\t\tint i, ret = 0;

\t\tif (!IS_ERR(clk)) {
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

\t\tfor_each_rtd_codec_dais(rtd, i, codec_dai) {
\t\t\tret = snd_soc_component_set_sysclk(codec_dai->component, 0,
\t\t\t\t\t\t\t   CS35L41_CLKID_SCLK, 6144000,
\t\t\t\t\t\t\t   SND_SOC_CLOCK_IN);
\t\t\tif (ret)
\t\t\t\tdev_err(rtd->card->dev, "cs35l41 component set_sysclk err: %d\\n", ret);
\t\t\tret = snd_soc_dai_set_sysclk(codec_dai, 0, 6144000,
\t\t\t\t\t\t   SND_SOC_CLOCK_IN);
\t\t\tif (ret)
\t\t\t\tdev_err(rtd->card->dev, "cs35l41 dai set_sysclk err: %d\\n", ret);
\t\t}
\t}
'''
assert a in s, 'hw params anchor'
s = s.replace(a, b, 1)
open(p, 'w').write(s)
print('machine driver clock/format patched')
