p = '/var/tmp/kbuild/sound/soc/soc-pcm.c'
s = open(p).read()

a = "\tfor_each_card_rtds(card, be) {\n\n\t\tif (!be->dai_link->no_pcm)\n"
b = ("\tfor_each_card_rtds(card, be) {\n"
     "\t\tdev_info(card->dev, \"dpcm_get_be: want=%s be=%s no_pcm=%d\\n\",\n"
     "\t\t\t widget->name, be->dai_link->name, be->dai_link->no_pcm);\n\n"
     "\t\tif (!be->dai_link->no_pcm)\n")
assert a in s, 'be loop'
s = s.replace(a, b, 1)

c = "\t\tfor_each_rtd_dais(be, i, dai) {\n\t\t\tw = snd_soc_dai_get_widget(dai, stream);\n"
d = (c + "\t\t\tdev_info(card->dev, \"dpcm_get_be: be=%s dai=%s widget=%s\\n\",\n"
         "\t\t\t\t be->dai_link->name, dai->name, w ? w->name : \"(null)\");\n")
assert c in s, 'dai loop'
s = s.replace(c, d, 1)

open(p, 'w').write(s)
print('patched dpcm_get_be debug v2')
