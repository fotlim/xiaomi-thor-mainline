p = '/var/tmp/kbuild/sound/soc/qcom/qdsp6/q6apm-lpass-dais.c'
s = open(p).read()
a = '''	cfg->slot_mask = ((dai->id & 0x1) ? tx_mask : rx_mask) & cap_mask;
		break;
'''
b = '''	cfg->slot_mask = ((dai->id & 0x1) ? tx_mask : rx_mask) & cap_mask;
		dev_info(dai->dev, "q6tdm_set_tdm_slot: id=%d slots=%d width=%d mask=0x%x\\n",
			 dai->id, slots, slot_width, cfg->slot_mask);
		break;
'''
assert a in s, 'tdm slot anchor'
s = s.replace(a, b, 1)
a = '''	struct audioreach_module_config *cfg = &dai_data->module_config[dai->id];
	struct q6apm_graph *graph;
	int graph_id = dai->id;
	int rc;
'''
b = '''	struct audioreach_module_config *cfg = &dai_data->module_config[dai->id];
	struct q6apm_graph *graph;
	int graph_id = dai->id;
	int rc;

	dev_info(dai->dev, "lpass prepare cfg: id=%d slot_mask=0x%x nslots=%u width=%u fmt=0x%x\\n",
		 dai->id, cfg->slot_mask, cfg->nslots_per_frame, cfg->slot_width, cfg->fmt);
'''
assert a in s, 'prepare cfg anchor'
s = s.replace(a, b, 1)
open(p, 'w').write(s)
print('patched tdm debug')
