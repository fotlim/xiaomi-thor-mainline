p = '/var/tmp/kbuild/sound/soc/codecs/cs35l41-lib.c'
s = open(p).read()
n = s.count('1000, 100000);')
assert n == 4, n
s = s.replace('1000, 100000);', '1000, 500000);')
open(p, 'w').write(s)
print('patched', n)
