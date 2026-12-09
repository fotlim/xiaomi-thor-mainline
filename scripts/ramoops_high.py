#!/usr/bin/env python3
"""把 ramoops reserved-memory 节点重定位到高地址（默认 0x900000000，8 MiB）。

用法: ramoops_high.py <in.dtb> <out.dtb> [addr_hex] [size_hex]

做法: dtb -> dts（dtc 往返）-> 正则替换 ramoops@... 节点 ->
      reg 改为 <addr_hi addr_lo size_hi size_lo>、加 no-map / mem-type=1 / pmsg-size -> dtc 回 dtb。

背景: 0xa7000000 在 fastboot-boot 工作流下会被 ABL 装载/冷复位清空；
     高地址（如 0x900000000）在真实 System RAM 内且远离 ABL 装载区。
"""
import os
import re
import subprocess
import sys
import tempfile

src = sys.argv[1]
dst = sys.argv[2]
addr = int(sys.argv[3], 0) if len(sys.argv) > 3 else 0x900000000
size = int(sys.argv[4], 0) if len(sys.argv) > 4 else 0x800000

dts = subprocess.run(['dtc', '-q', '-I', 'dtb', '-O', 'dts', src, '-o', '-'],
                     check=True, capture_output=True, text=True).stdout

pat = re.compile(r'\n\t\tramoops@[0-9a-fA-F]+ \{[^}]*?\n\t\t\};', re.S)
node = ('\n\t\tramoops@%x {\n'
        '\t\t\tcompatible = "ramoops";\n'
        '\t\t\treg = <0x%x 0x%08x 0x%x 0x%08x>;\n'
        '\t\t\trecord-size = <0x200000>;\n'
        '\t\t\tconsole-size = <0x200000>;\n'
        '\t\t\tpmsg-size = <0x200000>;\n'
        '\t\t\tmem-type = <1>;\n'
        '\t\t\tno-map;\n'
        '\t\t};') % (addr, addr >> 32, addr & 0xffffffff, size >> 32, size & 0xffffffff)

new, n = pat.subn(lambda m: node, dts, count=1)
if n != 1:
    sys.exit('ERROR: ramoops node not found (or found %d) in %s' % (n, src))

tmp = tempfile.NamedTemporaryFile('w', suffix='.dts', delete=False)
tmp.write(new)
tmp.close()
try:
    subprocess.run(['dtc', '-q', '-I', 'dts', '-O', 'dtb', '-o', dst, tmp.name], check=True)
finally:
    os.unlink(tmp.name)

print('ramoops_high: %s -> %s  addr=0x%x size=0x%x' % (src, dst, addr, size))