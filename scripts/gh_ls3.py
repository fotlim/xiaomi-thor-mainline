#!/usr/bin/env python3
import json, urllib.request

def get(path, ref='master'):
    url = f'https://api.github.com/repos/torvalds/linux/contents/{path}?ref={ref}'
    req = urllib.request.Request(url, headers={'User-Agent': 'x'})
    try:
        with urllib.request.urlopen(req, timeout=40) as r:
            return json.load(r)
    except Exception as e:
        return {'err': str(e)}

for ref in ['master', 'v6.14', 'v6.15', 'v6.16']:
    for p in ['drivers/virt/gunyah', 'include/linux/gunyah.h']:
        r = get(p, ref)
        if isinstance(r, list):
            print(ref, p, '-> FILES:', [x['name'] for x in r])
        elif isinstance(r, dict) and 'err' in r:
            print(ref, p, '->', r['err'])
        else:
            print(ref, p, '-> file ok')
