#!/usr/bin/env python3
# mk_init_p186.py: p185 + netcheck（TCP connect 1.1.1.1:80 实测外网）
src = '/mnt/f/thor/work/dts-mainline/scripts/init_p185.c'
dst = '/mnt/f/thor/work/dts-mainline/scripts/init_p186.c'
s = open(src, encoding='utf-8').read()
s = s.replace('probe184(NCM网卡+usb0静态IP; Win11原生):', 'probe186(NCM网卡+usb0静态IP+netcheck):', 1)
s = s.replace('probe185(', 'probe186(', 1)

# 加 SYS_connect 定义
s = s.replace('#define SYS_socket 198', '#define SYS_socket 198\n#define SYS_connect 203', 1)

# 加 netcheck 命令
anchor = '\t\t\t} else if (seq(line, "cat")) {'
assert anchor in s
cmd = '''\t\t\t} else if (seq(line, "netcheck")) {
\t\t\t\tstruct sa_in sa;
\t\t\t\tint fd = (int)sc3(SYS_socket, AF_INET_, 1, 0); /* SOCK_STREAM */
\t\t\t\tint cr;

\t\t\t\tmemzero_(&sa, sizeof(sa));
\t\t\t\tsa.sin_family = AF_INET_;
\t\t\t\tsa.sin_port = 0x5000;      /* 80，网络序 */
\t\t\t\tsa.sin_addr = ip4_(1, 1, 1, 1);
\t\t\t\tcr = (int)sc3(SYS_connect, fd, (s64)&sa, sizeof(sa));
\t\t\t\tput("[netcheck] tcp 1.1.1.1:80 connect ret=");
\t\t\t\tputn(cr);
\t\t\t\tput("\\r\\n");
\t\t\t\tsc1(SYS_close, fd);
\t\t\t} else if (seq(line, "cat")) {'''
s = s.replace(anchor, cmd, 1)
open(dst, 'w', encoding='utf-8').write(s)
print('init_p186.c 已生成')
