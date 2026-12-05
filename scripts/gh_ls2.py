#!/usr/bin/env python3
import json, urllib.request

def api(path, ref='master'):
    url = f'https://api.github.com/repos/torvalds/linux/contents/{path}?ref={ref}'
    req = urllib.request.Request(url, headers={'User-Agent': 'x'})
    try:
        with urllib.request.urlopen(req, timeout=40) as r:
            return json.load(r)
    except Exception as e:
        return {'__err__': str(e)}

print('== master drivers/virt ==', )
d = api('drivers/virt')
print([x['name'] for x in d] if isinstance(d, list) else d)

for p in ['drivers/virt/gunyah', 'include/linux/gunyah.h', 'include/uapi/linux/gunyah.h',
          'drivers/firmware/qcom/qcom_scm.c']:
    r = api(p)
    if isinstance(r, list):
        print(p, '->', [x['name'] for x in r])
    else:
        print(p, '->', r.get('__err__', r))
