#!/usr/bin/env python3
import json, urllib.request, base64

C = '4db95aa21ae4d2b0fc50c8e538e692bca8fd8c4c'
def get(url):
    req = urllib.request.Request(url, headers={'User-Agent': 'x'})
    try:
        with urllib.request.urlopen(req, timeout=40) as r:
            return r.read()
    except Exception as e:
        return None

# 目录列表（gitiles JSON: )]}' 前缀）
for path in ['drivers/virt/gunyah', 'include/linux/gunyah']:
    u = f'https://android.googlesource.com/kernel/common/+/{C}/{path}/?format=JSON'
    b = get(u)
    if not b:
        print(path, '-> (dir 404)')
        continue
    txt = b.decode('utf-8', 'replace')
    txt = txt.split('\n', 1)[1] if txt.startswith(")]}'") else txt
    try:
        d = json.loads(txt)
        print(path, '->', [e['name'] for e in d.get('entries', [])])
    except Exception as e:
        print(path, 'parse err', e, txt[:120])
