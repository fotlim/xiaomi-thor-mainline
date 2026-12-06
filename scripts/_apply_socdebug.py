import sys
p = '/var/tmp/kbuild/sound/soc/soc-pcm.c'
s = open(p).read()

a = """\tret = snd_soc_link_prepare(substream);
\tif (ret < 0)
\t\tgoto out;

\tret = snd_soc_pcm_component_prepare(substream);
\tif (ret < 0)
\t\tgoto out;

\tret = snd_soc_pcm_dai_prepare(substream);
\tif (ret < 0)
\t\tgoto out;
"""
b = """\tret = snd_soc_link_prepare(substream);
\tif (ret < 0) {
\t\tdev_info(rtd->dev, "soc_pcm_prepare: link ret=%d\\n", ret);
\t\tgoto out;
\t}

\tret = snd_soc_pcm_component_prepare(substream);
\tif (ret < 0) {
\t\tdev_info(rtd->dev, "soc_pcm_prepare: component ret=%d\\n", ret);
\t\tgoto out;
\t}

\tret = snd_soc_pcm_dai_prepare(substream);
\tif (ret < 0) {
\t\tdev_info(rtd->dev, "soc_pcm_prepare: dai ret=%d\\n", ret);
\t\tgoto out;
\t}
"""
assert a in s, 'prepare anchor'
s = s.replace(a, b, 1)

c = """\tret = __soc_pcm_prepare(rtd, substream);
\tsnd_soc_dpcm_mutex_unlock(rtd);
"""
d = """\tret = __soc_pcm_prepare(rtd, substream);
\tdev_info(rtd->dev, "soc_pcm_prepare: link=%s ret=%d\\n",
\t\t rtd->dai_link->name, ret);
\tsnd_soc_dpcm_mutex_unlock(rtd);
"""
assert c in s, 'wrapper anchor'
s = s.replace(c, d, 1)
open(p, 'w').write(s)
print('patched soc-pcm')
