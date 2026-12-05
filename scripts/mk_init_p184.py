#!/usr/bin/env python3
# mk_init_p184.py: 把 p183 的 RNDIS 换成 NCM（Windows 11 原生支持，RNDIS 已弃用）
src = '/mnt/f/thor/work/dts-mainline/scripts/init_p183.c'
dst = '/mnt/f/thor/work/dts-mainline/scripts/init_p184.c'
s = open(src, encoding='utf-8').read()
s = s.replace('probe183(p182+RNDIS网卡+usb0静态IP):', 'probe184(NCM网卡+usb0静态IP; Win11原生):', 1)

# 函数路径与 os_desc 接口名 rndis -> ncm
s = s.replace('functions/rndis.usb0', 'functions/ncm.usb0')
s = s.replace('interface.rndis', 'interface.ncm')
# Microsoft NCM 的 compatible id 是 WINNCM
s = s.replace('/compatible_id", "RNDIS"', '/compatible_id", "WINNCM"')
# 注释
s = s.replace('RNDIS：USB 网卡（Windows 通过 os_desc 免驱自动识别）',
              'NCM：USB 网卡（Windows 11 原生支持；RNDIS 已从 Win11 移除）')

open(dst, 'w', encoding='utf-8').write(s)
print('init_p184.c 已生成')
print('  校验: rndis 残留 =', s.count('rndis'))
