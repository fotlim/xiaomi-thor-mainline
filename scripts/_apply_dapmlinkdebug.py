p = '/var/tmp/kbuild/sound/soc/soc-dapm.c'
s = open(p).read()

a = """\t\tif (!dai_w->priv) {
\t\t\tdev_dbg(card->dev, \"dai widget %s has no DAI\\n\",
\t\t\t\tdai_w->name);
\t\t\tcontinue;
\t\t}
"""
b = """\t\tif (!dai_w->priv) {
\t\t\tdev_info(card->dev, \"linkdai: %s has no DAI\\n\", dai_w->name);
\t\t\tcontinue;
\t\t}
\t\tdev_info(card->dev, \"linkdai: widget=%s sname=%s dapm=%s\\n\",
\t\t\t dai_w->name, dai_w->sname ? dai_w->sname : \"(null)\",
\t\t\t dev_name(dai_w->dapm->dev));
"""
assert a in s, 'dai priv anchor'
s = s.replace(a, b, 1)

c = """\t\t\tif (!w->sname || !strstr(w->sname, dai_w->sname))
\t\t\t\tcontinue;
"""
d = """\t\t\tif (!w->sname || !strstr(w->sname, dai_w->sname)) {
\t\t\t\tif (w->sname && !strcmp(w->sname, \"MultiMedia1 Playback\"))
\t\t\t\t\tdev_info(card->dev, \"linkdai: skip %s sname=%s\\n\",
\t\t\t\t\t\t w->name, w->sname);
\t\t\t\tcontinue;
\t\t\t}
\t\t\tdev_info(card->dev, \"linkdai: match %s sname=%s\\n\",
\t\t\t\t w->name, w->sname);
"""
assert c in s, 'sname anchor'
s = s.replace(c, d, 1)
open(p, 'w').write(s)
print('patched dapm link debug v2')
