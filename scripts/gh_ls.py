#!/usr/bin/env python3
# gh_ls.py: 列出上游 v6.14 某目录，并查找 gunyah 相关文件
import json, urllib.request, sys

def api(path, ref='v6.14'):
    url = f'https://api.github.com/repos/torvalds/linux/contents/{path}?ref={ref}'
    req = urllib.request.Request(url, headers={'User-Agent': 'x'})
    try:
        with urllib.request.urlopen(req, timeout=40) as r:
            return json.load(r)
    except Exception as e:
        return {'__err__': str(e)}

d = api('drivers/virt')
if isinstance(d, list):
    print('drivers/virt:', [x['name'] for x in d])
else:
    print('drivers/virt:', d)

for p in ['drivers/virt/gunyah', 'drivers/soc/qcom/gunyah', 'include/linux/gunyah.h',
          'include/uapi/linux/gunyah.h']:
    r = api(p)
    if isinstance(r, list):
        print(p, '->', [x['name'] for x in r])
    else:
        print(p, '->', r)
