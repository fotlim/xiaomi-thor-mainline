p = '/var/tmp/kbuild/sound/soc/soc-pcm.c'
s = open(p).read()

a = """\tpaths = snd_soc_dapm_dai_get_connected_widgets(cpu_dai, stream, list,
\t\t\tfe->card->component_chaining ?
\t\t\t\tNULL : dpcm_end_walk_at_be);
"""
b = """\t{
\t\tstruct snd_soc_dapm_widget *dw = snd_soc_dai_get_widget(cpu_dai, stream);
\t\tdev_info(fe->dev, "dpcm_path_get: widget=%px name=%s\\n", dw,
\t\t\t dw ? dw->name : "(null)");
\t}
""" + a
assert a in s
s = s.replace(a, b, 1)
open(p, 'w').write(s)
print('patched widget debug')
