p = '/var/tmp/kbuild/sound/soc/soc-pcm.c'
s = open(p).read()

a = """\tpaths = snd_soc_dapm_dai_get_connected_widgets(cpu_dai, stream, list,
\t\t\tfe->card->component_chaining ?
\t\t\t\tNULL : dpcm_end_walk_at_be);
"""
b = a + """\tdev_info(fe->dev, "dpcm_path_get: dai=%s stream=%d paths=%d\\n",
\t\t cpu_dai->name, stream, paths);
"""
assert a in s, 'path anchor'
s = s.replace(a, b, 1)

c = """\tdev_dbg(fe->dev, "ASoC: found %d new BE paths\\n", new);
\treturn new;
"""
d = """\tdev_info(fe->dev, "dpcm_add_paths: stream=%d new=%d\\n", stream, new);
\treturn new;
"""
assert c in s, 'add anchor'
s = s.replace(c, d, 1)

e = """\t\t\tif (w == widget)
\t\t\t\treturn be;
"""
f = """\t\t\tif (w == widget) {
\t\t\t\tdev_info(card->dev, "dpcm_get_be: widget=%s -> %s\\n",
\t\t\t\t\t widget->name, be->dai_link->name);
\t\t\t\treturn be;
\t\t\t}
"""
assert e in s, 'getbe anchor'
s = s.replace(e, f, 1)
open(p, 'w').write(s)
print('patched dpcm debug')
