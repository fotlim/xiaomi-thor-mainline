p = '/var/tmp/kbuild/sound/soc/qcom/qdsp6/q6prm.h'
s = open(p).read().replace('#define Q6PRM_LPASS_CLK_ID_TER_TDM_IBIT                          0x204', '#define Q6PRM_LPASS_CLK_ID_TER_TDM_IBIT                          39')
open(p, 'w').write(s)
print('q6prm tdm id 39')
