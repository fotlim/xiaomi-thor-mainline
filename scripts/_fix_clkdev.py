p = '/var/tmp/kbuild/sound/soc/qcom/sc8280xp.c'
s = open(p).read()
s = s.replace('clk_get(rtd->dev, "tdm_ibit")', 'clk_get(rtd->card->dev, "tdm_ibit")')
open(p, 'w').write(s)
print('patched card dev')
