p = '/var/tmp/kbuild/sound/soc/qcom/qdsp6/audioreach.c'
s = open(p).read()
a = '''	struct apm_tdm_module_intf_cfg *intf_cfg;
	struct apm_tdm_module_lane_cfg *lane_cfg;
	struct apm_module_hw_ep_mf_cfg *hw_cfg;
	struct apm_module_param_data *param_data;
	int ic_sz = APM_TDM_INTF_CFG_PSIZE;
	int lane_sz = APM_TDM_LANE_CFG_PSIZE;
	int ep_sz = APM_HW_EP_CFG_PSIZE;
	int size = ic_sz + lane_sz + ep_sz;
'''
b = '''	struct apm_tdm_module_intf_cfg *intf_cfg;
	struct apm_tdm_module_lane_cfg *lane_cfg;
	struct apm_module_hw_ep_mf_cfg *hw_cfg;
	struct apm_module_frame_size_factor_cfg *fs_cfg;
	struct apm_module_param_data *param_data;
	int ic_sz = APM_TDM_INTF_CFG_PSIZE;
	int lane_sz = APM_TDM_LANE_CFG_PSIZE;
	int ep_sz = APM_HW_EP_CFG_PSIZE;
	int fs_sz = APM_FS_CFG_PSIZE;
	int size = ic_sz + lane_sz + ep_sz + fs_sz;
'''
assert a in s
s = s.replace(a, b, 1)
a = '''	hw_cfg->mf.sample_rate = cfg->sample_rate;
	hw_cfg->mf.bit_width = cfg->bit_width;
	hw_cfg->mf.num_channels = cfg->num_channels;
	hw_cfg->mf.data_format = module->data_format;

	rc = q6apm_send_cmd_sync(graph->apm, pkt, 0);
'''
b = '''	hw_cfg->mf.sample_rate = cfg->sample_rate;
	hw_cfg->mf.bit_width = cfg->bit_width;
	hw_cfg->mf.num_channels = cfg->num_channels;
	hw_cfg->mf.data_format = module->data_format;

	p += ep_sz;
	fs_cfg = p;
	param_data = &fs_cfg->param_data;
	param_data->module_instance_id = module->instance_id;
	param_data->error_code = 0;
	param_data->param_id = PARAM_ID_HW_EP_FRAME_SIZE_FACTOR;
	param_data->param_size = fs_sz - APM_MODULE_PARAM_DATA_SIZE;
	fs_cfg->frame_size_factor = 1;

	rc = q6apm_send_cmd_sync(graph->apm, pkt, 0);
'''
assert a in s
s = s.replace(a, b, 1)
open(p, 'w').write(s)
print('tdm frame size factor added')
