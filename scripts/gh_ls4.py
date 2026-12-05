#!/usr/bin/env python3
import json, urllib.request
def head(path, ref='master'):
    url = f'https://api.github.com/repos/torvalds/linux/contents/{path}?ref={ref}'
    req = urllib.request.Request(url, headers={'User-Agent': 'x'})
    try:
        with urllib.request.urlopen(req, timeout=30) as r:
            return 'EXISTS'
    except Exception as e:
        return str(e)
for p in ['drivers/soc/qcom/gh_rm_drv.c','drivers/soc/qcom/gunyah.c','include/linux/gunyah_rm.h',
          'include/uapi/linux/gunyah.h','drivers/gunyah/rm.c','drivers/virt/gunyah/rm.c',
          'drivers/firmware/qcom/gunyah_rm.c','drivers/tee/qcomtee']:
    print(f'{p:45s} {head(p)}')
