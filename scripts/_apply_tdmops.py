p = '/var/tmp/kbuild/sound/soc/qcom/qdsp6/q6apm-lpass-dais.c'
s = open(p).read()
a = "\tcfg.q6i2s_ops = &q6i2s_ops;\n"
b = "\tcfg.q6i2s_ops = &q6i2s_ops;\n\tcfg.q6tdm_ops = &q6i2s_ops;\n"
assert a in s, 'cfg anchor'
s = s.replace(a, b, 1)
open(p, 'w').write(s)
print('patched q6tdm_ops')
