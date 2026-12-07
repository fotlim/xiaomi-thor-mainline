p = '/var/tmp/kbuild/sound/soc/qcom/qdsp6/q6apm-lpass-dais.c'
s = open(p).read()

a = """static int q6apm_lpass_dai_prepare(struct snd_pcm_substream *substream, struct snd_soc_dai *dai)
{
	struct q6apm_lpass_dai_data *dai_data = dev_get_drvdata(dai->dev);
	struct audioreach_module_config *cfg = &dai_data->module_config[dai->id];
	struct q6apm_graph *graph;
	int graph_id = dai->id;
	int rc;
"""
b = a + """
	dev_info(dai->dev, "lpass prepare: dai=%s id=%d stream=%d rate=%u ch=%u bw=%u\\n",
		 dai->name, dai->id, substream->stream,
		 cfg->sample_rate, cfg->num_channels, cfg->bit_width);
"""
assert a in s
s = s.replace(a, b, 1)

c = """	rc = q6apm_graph_start(dai_data->graph[dai->id]);
	if (rc < 0) {
		dev_err(dai->dev, "fail to start APM port %x\\n", dai->id);
		goto err;
	}
	dai_data->is_port_started[dai->id] = true;
"""
d = """	rc = q6apm_graph_start(dai_data->graph[dai->id]);
	dev_info(dai->dev, "lpass graph_start dai=%s id=%d ret=%d\\n", dai->name, dai->id, rc);
	if (rc < 0) {
		dev_err(dai->dev, "fail to start APM port %x\\n", dai->id);
		goto err;
	}
	dai_data->is_port_started[dai->id] = true;
"""
assert c in s
s = s.replace(c, d, 1)
open(p, 'w').write(s)
print('patched lpass debug')
