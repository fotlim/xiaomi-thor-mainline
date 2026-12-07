p = '/var/tmp/kbuild/sound/soc/qcom/sc8280xp.c'
s = open(p).read()
a = '''\tcase DISPLAY_PORT_RX_1 ... DISPLAY_PORT_RX_7:
\t\tdp_pcm_id = cpu_dai->id - DISPLAY_PORT_RX_1 + 1;
\t\tdp_jack = &data->dp_jack[dp_pcm_id];
\t\tbreak;
'''
b = a + '''\tcase TERTIARY_TDM_RX_0:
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
assert a in s
s = s.replace(a, b, 1)
open(p, 'w').write(s)
print('sc8280xp TDM fmt added')
