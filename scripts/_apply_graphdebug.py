p = '/var/tmp/kbuild/sound/soc/qcom/qdsp6/audioreach.c'
s = open(p).read()
a = '''\taudioreach_populate_graph(apm, info, &params, sg_list, num_sub_graphs);

\treturn pkt;
'''
b = '''\taudioreach_populate_graph(apm, info, &params, sg_list, num_sub_graphs);

\tlist_for_each_entry(sgs, sg_list, node) {
\t\tdev_info(apm->dev, \"GRAPH_OPEN sg=0x%x dir=%u sid=%u\\n\",
\t\t\t sgs->sub_graph_id, sgs->direction, sgs->scenario_id);
\t\tlist_for_each_entry(container, &sgs->container_list, node) {
\t\t\tdev_info(apm->dev, \"GRAPH_OPEN  cont=0x%x cap=0x%x pos=0x%x stack=%u dom=%u nmod=%u\\n\",
\t\t\t\t container->container_id, container->capability_id,
\t\t\t\t container->graph_pos, container->stack_size,
\t\t\t\t container->proc_domain, container->num_modules);
\t\t\tlist_for_each_entry(module, &container->modules_list, node)
\t\t\t\tdev_info(apm->dev, \"GRAPH_OPEN   mod=0x%x iid=0x%x conns=%u\\n\",
\t\t\t\t\t module->module_id, module->instance_id, module->num_connections);
\t\t}
\t}

\treturn pkt;
'''
assert a in s
s = s.replace(a, b, 1)
open(p, 'w').write(s)
print('graph open debug')
