p = '/var/tmp/kbuild/sound/soc/qcom/qdsp6/topology.c'
s = open(p).read()
a = '''		case AR_TKN_U32_MODULE_HW_IF_IDX:
			if (val > U16_MAX)
				return -EINVAL;
			mod->hw_interface_idx = val;
			break;
		case AR_TKN_U32_MODULE_FMT_DATA:
'''
b = '''		case AR_TKN_U32_MODULE_HW_IF_IDX:
			if (val > U16_MAX)
				return -EINVAL;
			mod->hw_interface_idx = val;
			break;
		case AR_TKN_U32_MODULE_HW_IF_TYPE:
			mod->hw_interface_type = val;
			break;
		case AR_TKN_U32_MODULE_FMT_DATA:
'''
assert a in s
s = s.replace(a, b, 1)

a = '''	case MODULE_ID_AUDIO_IF_SINK:
	case MODULE_ID_AUDIO_IF_SOURCE:
		ret = audioreach_widget_audio_if_module_load(mod, mod_array);
		if (ret)
			return ret;
		break;
'''
b = a + '''	case MODULE_ID_TDM_SINK:
	case MODULE_ID_TDM_SOURCE:
		ret = audioreach_widget_audio_if_module_load(mod, mod_array);
		if (ret)
			return ret;
		break;
'''
assert a in s
s = s.replace(a, b, 1)
open(p, 'w').write(s)
print('topology tdm ok')
