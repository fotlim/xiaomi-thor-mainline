p = '/var/tmp/kbuild/include/uapi/sound/snd_ar_tokens.h'
s = open(p).read()
block = '''#define AR_TKN_U16_MODULE_SYNC_SRC		262
#define AR_TKN_U16_MODULE_CTRL_DATA_OUT_ENABLE	263
#define AR_TKN_U32_MODULE_SLOT_MASK		264
#define AR_TKN_U16_MODULE_NSLOTS_PER_FRAME	265
#define AR_TKN_U16_MODULE_SLOT_WIDTH		266
#define AR_TKN_U16_MODULE_SYNC_MODE		267
#define AR_TKN_U16_MODULE_CTRL_INVERT_SYNC_PULSE	268
#define AR_TKN_U16_MODULE_CTRL_SYNC_DATA_DELAY	269
#define AR_TKN_U16_MODULE_INTF_MODE		270
#define AR_TKN_U16_MODULE_QAIF_TYPE		271
#define AR_TKN_U32_MODULE_ACTIVE_LANE_MASK	272
#define AR_TKN_U32_MODULE_FRAME_SYNC_RATE	273
#define AR_TKN_U16_MODULE_BIT_CLK_TYPE		274
#define AR_TKN_U8_MODULE_INV_INT_BIT_CLK	275
#define AR_TKN_U8_MODULE_INV_EXT_BIT_CLK	276

#define AR_AUDIO_IF_SYNC_SRC_EXTERNAL		0
#define AR_AUDIO_IF_SYNC_SRC_INTERNAL		1
#define AR_AUDIO_IF_CTRL_DATA_OE_DISABLE	0
#define AR_AUDIO_IF_CTRL_DATA_OE_ENABLE		1
#define AR_AUDIO_IF_INTF_MODE_TDM		0
#define AR_AUDIO_IF_INTF_MODE_PCM		1
#define AR_AUDIO_IF_INTF_MODE_I2S		2
#define AR_AUDIO_IF_FRAME_SYNC_MODE_SHORT	0
#define AR_AUDIO_IF_FRAME_SYNC_MODE_ONE_SLOT	1
#define AR_AUDIO_IF_FRAME_SYNC_MODE_LONG	2
#define AR_AUDIO_IF_SYNC_NORMAL			0
#define AR_AUDIO_IF_SYNC_INVERTED		1
#define AR_AUDIO_IF_DATA_DELAY_NONE		0
#define AR_AUDIO_IF_DATA_DELAY_1_CYCLE		1
#define AR_AUDIO_IF_DATA_DELAY_2_CYCLE		2
#define AR_AUDIO_IF_BIT_CLK_INTERNAL		0
#define AR_AUDIO_IF_BIT_CLK_EXTERNAL		1
#define AR_AUDIO_IF_BIT_CLK_SKIP		2
#define AR_AUDIO_IF_CLK_NORMAL			0
#define AR_AUDIO_IF_CLK_INVERTED		1

'''
anchor = '#endif /* __SND_AR_TOKENS_H__ */'
assert anchor in s
s = s.replace(anchor, block + anchor, 1)
open(p, 'w').write(s)
print('uapi tokens ok')

p = '/var/tmp/kbuild/sound/soc/qcom/qdsp6/audioreach.h'
s = open(p).read()
a = '#define MODULE_ID_DISPLAY_PORT_SINK\t0x07001069\n'
b = a + '#define MODULE_ID_AUDIO_IF_SINK\t\t0x0700117C\n#define MODULE_ID_AUDIO_IF_SOURCE\t0x0700117D\n'
assert a in s
s = s.replace(a, b, 1)
open(p, 'w').write(s)
print('module ids ok')

p = '/var/tmp/kbuild/sound/soc/qcom/qdsp6/audioreach.c'
s = open(p).read()
a = '\tcase MODULE_ID_GAPLESS:\n\t\trc = audioreach_gapless_set_media_format(graph, module, cfg);\n\t\tbreak;\n'
b = a + '\tcase MODULE_ID_AUDIO_IF_SOURCE:\n\tcase MODULE_ID_AUDIO_IF_SINK:\n\t\trc = audioreach_audio_if_set_media_format(graph, module, cfg);\n\t\tbreak;\n'
assert a in s
s = s.replace(a, b, 1)
open(p, 'w').write(s)
print('media format cases ok')

p = '/var/tmp/kbuild/sound/soc/qcom/qdsp6/q6apm-lpass-dais.c'
s = open(p).read()
s = s.replace('\t.shutdown\t= q6i2s_lpass_dai_shutdown,\n\t.set_tdm_slot\t= q6tdm_set_tdm_slot,\n\t.hw_params\t= q6dma_hw_params,\n\t.set_fmt\t= q6i2s_set_fmt,\n\t.set_sysclk\t= q6i2s_set_sysclk,\n\t.trigger\t= q6apm_lpass_dai_trigger,\n',
              '\t.shutdown\t= q6apm_lpass_dai_shutdown,\n\t.set_tdm_slot\t= q6tdm_set_tdm_slot,\n\t.hw_params\t= q6dma_hw_params,\n\t.set_fmt\t= q6i2s_set_fmt,\n', 1)
s = s.replace('\tcfg.q6i2s_ops = &q6i2s_ops;\n\tcfg.q6tdm_ops = &q6i2s_ops;\n\tcfg.q6dma_ops = &q6dma_ops;\n\tcfg.q6hdmi_ops = &q6hdmi_ops;\n\tcfg.q6tdm_ops = &q6tdm_ops;\n',
              '\tcfg.q6i2s_ops = &q6i2s_ops;\n\tcfg.q6dma_ops = &q6dma_ops;\n\tcfg.q6hdmi_ops = &q6hdmi_ops;\n\tcfg.q6tdm_ops = &q6tdm_ops;\n', 1)
open(p, 'w').write(s)
print('q6tdm ops adapted')
