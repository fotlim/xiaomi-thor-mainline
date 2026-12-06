import re
p = '/var/tmp/kbuild/sound/soc/qcom/qdsp6/q6apm-dai.c'
s = open(p).read()

a = "\tprtd->graph = q6apm_graph_open(dev, event_handler, prtd, graph_id);\n\tif (IS_ERR(prtd->graph)) {\n\t\tdev_err(dev, \"%s: Could not allocate memory\\n\", __func__);\n\t\tret = PTR_ERR(prtd->graph);\n\t\tgoto err;\n\t}\n"
assert a in s, 'open anchor'
s = s.replace(a, a + "\n\tdev_info(dev, \"q6apm-dai open: graph_id=%d graph=%px\\n\", graph_id, prtd->graph);\n", 1)

b = "\tpdata = snd_soc_component_get_drvdata(component);\n\tif (!pdata)\n\t\treturn -EINVAL;\n\n"
assert b in s, 'prepare anchor'
s = s.replace(b, b + "\tdev_info(dev, \"q6apm-dai prepare: prtd=%px graph=%px state=%d rate=%u ch=%u\\n\",\n\t\t prtd, prtd ? prtd->graph : NULL, prtd ? prtd->state : -1,\n\t\t runtime->rate, runtime->channels);\n\n", 1)

c = "\tret = q6apm_graph_prepare(prtd->graph);\n"
assert c in s, 'graph prepare anchor'
s = s.replace(c, c + "\tdev_info(dev, \"q6apm-dai graph_prepare ret=%d\\n\", ret);\n", 1)

open(p, 'w').write(s)
print('patched')
