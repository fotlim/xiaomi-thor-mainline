p = '/var/tmp/kbuild/sound/soc/qcom/sc8280xp.c'
s = open(p).read()
if '#include <linux/clk.h>' not in s:
    s = s.replace('#include <linux/module.h>\n', '#include <linux/module.h>\n#include <linux/clk.h>\n', 1)
a = '''static int sc8280xp_snd_hw_params(struct snd_pcm_substream *substream,
				struct snd_pcm_hw_params *params)
{
	struct snd_soc_pcm_runtime *rtd = snd_soc_substream_to_rtd(substream);
	struct snd_soc_dai *cpu_dai = snd_soc_rtd_to_cpu(rtd, 0);
	struct sc8280xp_snd_data *pdata = snd_soc_card_get_drvdata(rtd->card);

	return qcom_snd_sdw_hw_params(substream, params, &pdata->sruntime[cpu_dai->id]);
}
'''
b = '''static int sc8280xp_snd_hw_params(struct snd_pcm_substream *substream,
				struct snd_pcm_hw_params *params)
{
	struct snd_soc_pcm_runtime *rtd = snd_soc_substream_to_rtd(substream);
	struct snd_soc_dai *cpu_dai = snd_soc_rtd_to_cpu(rtd, 0);
	struct sc8280xp_snd_data *pdata = snd_soc_card_get_drvdata(rtd->card);

	if (cpu_dai->id == TERTIARY_TDM_RX_0) {
		struct clk *clk = clk_get(rtd->dev, "tdm_ibit");
		int ret = 0;

		if (!IS_ERR(clk)) {
			ret = clk_prepare_enable(clk);
			dev_info(rtd->dev, "tdm_ibit clk enable ret=%d\\n", ret);
			clk_put(clk);
		} else {
			dev_info(rtd->dev, "tdm_ibit clk missing\\n");
		}
	}

	return qcom_snd_sdw_hw_params(substream, params, &pdata->sruntime[cpu_dai->id]);
}
'''
assert a in s
s = s.replace(a, b, 1)
open(p, 'w').write(s)
print('sc8280 clock enable added')
