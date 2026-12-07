p = '/var/tmp/kbuild/sound/soc/qcom/qdsp6/audioreach.c'
s = open(p).read()

a = '#define APM_HW_EP_CFG_PSIZE ALIGN(sizeof(struct apm_module_hw_ep_mf_cfg), 8)\n'
b = a + '''
struct apm_tdm_module_intf_cfg {
	struct apm_module_param_data param_data;
	struct param_id_tdm_intf_cfg cfg;
} __packed;
#define APM_TDM_INTF_CFG_PSIZE ALIGN(sizeof(struct apm_tdm_module_intf_cfg), 8)

struct apm_tdm_module_lane_cfg {
	struct apm_module_param_data param_data;
	struct param_id_tdm_lane_cfg cfg;
} __packed;
#define APM_TDM_LANE_CFG_PSIZE ALIGN(sizeof(struct apm_tdm_module_lane_cfg), 8)
'''
assert a in s, 'struct anchor'
s = s.replace(a, b, 1)

func = r'''
static int audioreach_tdm_set_media_format(struct q6apm_graph *graph,
					   struct audioreach_module *module,
					   struct audioreach_module_config *cfg)
{
	struct apm_tdm_module_intf_cfg *intf_cfg;
	struct apm_tdm_module_lane_cfg *lane_cfg;
	struct apm_module_hw_ep_mf_cfg *hw_cfg;
	struct apm_module_param_data *param_data;
	int ic_sz = APM_TDM_INTF_CFG_PSIZE;
	int lane_sz = APM_TDM_LANE_CFG_PSIZE;
	int ep_sz = APM_HW_EP_CFG_PSIZE;
	int size = ic_sz + lane_sz + ep_sz;
	u32 slot_mask = cfg->slot_mask ? cfg->slot_mask : module->slot_mask;
	u16 nslots = cfg->nslots_per_frame ? (u16)cfg->nslots_per_frame :
					    module->nslots_per_frame;
	u16 width = cfg->slot_width ? (u16)cfg->slot_width : module->slot_width;
	struct gpr_pkt *pkt;
	void *p;
	int rc;

	pkt = audioreach_alloc_apm_cmd_pkt(size, APM_CMD_SET_CFG, 0);
	if (IS_ERR(pkt))
		return PTR_ERR(pkt);

	p = (void *)pkt + GPR_HDR_SIZE + APM_CMD_HDR_SIZE;
	intf_cfg = p;
	param_data = &intf_cfg->param_data;
	param_data->module_instance_id = module->instance_id;
	param_data->error_code = 0;
	param_data->param_id = PARAM_ID_TDM_INTF_CFG;
	param_data->param_size = ic_sz - APM_MODULE_PARAM_DATA_SIZE;
	intf_cfg->cfg.lpaif_type = module->hw_interface_type;
	intf_cfg->cfg.intf_idx = module->hw_interface_idx;
	intf_cfg->cfg.sync_src = module->sync_src;
	intf_cfg->cfg.ctrl_data_out_enable = module->ctrl_data_out_enable;
	intf_cfg->cfg.slot_mask = slot_mask;
	intf_cfg->cfg.nslots_per_frame = nslots;
	intf_cfg->cfg.slot_width = width;
	intf_cfg->cfg.sync_mode = module->sync_mode;
	intf_cfg->cfg.ctrl_invert_sync_pulse = module->ctrl_invert_sync_pulse;
	intf_cfg->cfg.ctrl_sync_data_delay = module->ctrl_sync_data_delay;
	intf_cfg->cfg.reserved = 0;

	p += ic_sz;
	lane_cfg = p;
	param_data = &lane_cfg->param_data;
	param_data->module_instance_id = module->instance_id;
	param_data->error_code = 0;
	param_data->param_id = PARAM_ID_TDM_LANE_CFG;
	param_data->param_size = lane_sz - APM_MODULE_PARAM_DATA_SIZE;
	lane_cfg->cfg.lane_mask = module->active_lane_mask;
	lane_cfg->cfg.reserved = 0;

	p += lane_sz;
	hw_cfg = p;
	param_data = &hw_cfg->param_data;
	param_data->module_instance_id = module->instance_id;
	param_data->error_code = 0;
	param_data->param_id = PARAM_ID_HW_EP_MF_CFG;
	param_data->param_size = ep_sz - APM_MODULE_PARAM_DATA_SIZE;
	hw_cfg->mf.sample_rate = cfg->sample_rate;
	hw_cfg->mf.bit_width = cfg->bit_width;
	hw_cfg->mf.num_channels = cfg->num_channels;
	hw_cfg->mf.data_format = module->data_format;

	rc = q6apm_send_cmd_sync(graph->apm, pkt, 0);
	kfree(pkt);
	return rc;
}

'''
anchor = 'static int audioreach_i2s_set_media_format(struct q6apm_graph *graph,'
assert anchor in s, 'func anchor'
s = s.replace(anchor, func + anchor, 1)

a = '''	case MODULE_ID_AUDIO_IF_SOURCE:
	case MODULE_ID_AUDIO_IF_SINK:
		rc = audioreach_audio_if_set_media_format(graph, module, cfg);
		break;
'''
b = a + '''	case MODULE_ID_TDM_SOURCE:
	case MODULE_ID_TDM_SINK:
		rc = audioreach_tdm_set_media_format(graph, module, cfg);
		break;
'''
assert a in s, 'switch anchor'
s = s.replace(a, b, 1)
open(p, 'w').write(s)
print('audioreach tdm ok v2')
