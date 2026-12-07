p = '/var/tmp/kbuild/sound/soc/qcom/sc8280xp.c'
s = open(p).read()
a = '''\tcase TX_CODEC_DMA_TX_3:
\t\tchannels->min = 1;
\t\tbreak;
\tdefault:
\t\tbreak;
\t}
'''
b = '''\tcase TX_CODEC_DMA_TX_3:
\t\tchannels->min = 1;
\t\tbreak;
\tcase TERTIARY_TDM_RX_0:
\t\t/* 4 slots x 32-bit, two active slots; TDM bit clock 6.144 MHz */
\t\tsnd_soc_dai_set_tdm_slot(cpu_dai, 0x3, 0x3, 4, 32);
\t\tsnd_soc_dai_set_sysclk(cpu_dai, Q6AFE_LPASS_CLK_ID_TER_TDM_IBIT,
\t\t\t\t       6144000, SNDRV_PCM_STREAM_PLAYBACK);
\t\tbreak;
\tdefault:
\t\tbreak;
\t}
'''
assert a in s
s = s.replace(a, b, 1)
open(p, 'w').write(s)
print('patched sc8280xp TDM fixup')
