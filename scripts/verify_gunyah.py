#!/usr/bin/env python3
# verify_gunyah.py: 分别核实 torvalds/linux(mainline) 与 android common kernel 是否有 gunyah
import json, urllib.request, sys

def gh_exists(path, ref):
    url = f'https://api.github.com/repos/torvalds/linux/contents/{path}?ref={ref}'
    req = urllib.request.Request(url, headers={'User-Agent': 'x'})
    try:
        with urllib.request.urlopen(req, timeout=30) as r:
            return True
    except Exception as e:
        return False

def fetch(url):
    req = urllib.request.Request(url, headers={'User-Agent': 'x'})
    try:
        with urllib.request.urlopen(req, timeout=30) as r:
            return r.read()[:400]
    except Exception as e:
        return ('ERR', str(e))

print('=== torvalds/linux (mainline) ===')
for path in ['drivers/virt/gunyah', 'drivers/virt/gunyah/rsc_mgr.c', 'include/linux/gunyah.h']:
    for ref in ['master', 'v6.14']:
        print(f'  {ref:8s} {path:38s} exists={gh_exists(path, ref)}')

print()
print('=== android.googlesource.com/kernel/common (ACK) 指定 commit ===')
C = '4db95aa21ae4d2b0fc50c8e538e692bca8fd8c4c'
u = f'https://android.googlesource.com/kernel/common/+/{C}/drivers/virt/gunyah/rsc_mgr.c?format=TEXT'
b = fetch(u)
print('  rsc_mgr.c ->', (b[:60] if isinstance(b, bytes) else b))
# 目录列表
u2 = 'https://android.googlesource.com/kernel/common/+/refs/heads/android-mainline/drivers/virt/gunyah/?format=JSON'
print('  android-mainline dir ->', fetch(u2)[:200])
