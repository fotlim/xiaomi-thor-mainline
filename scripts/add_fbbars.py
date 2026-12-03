#!/usr/bin/env python3
# add_fbbars.py: 给 console 加 fbbars 命令 —— 画黑白竖条（只用亮度，不依赖颜色辨识）
import re
src = '/mnt/f/thor/work/dts-mainline/scripts/init_p178.c'
dst = '/mnt/f/thor/work/dts-mainline/scripts/init_p179.c'
s = open(src, encoding='utf-8').read()

s = s.replace('probe178:', 'probe179: p178 + fbbars（黑白竖条，只用亮度测试）')

anchor = '\t\t\t} else if (seq(line, "cat")) {\n'
assert anchor in s, 'anchor not found'

block = '''\t\t\t} else if (seq(line, "fbbars")) {
\t\t\t\t/* fbbars：画 8 条黑白相间的竖条，只用亮度判断解码是否工作 */
\t\t\t\ts64 fd = sc4(SYS_openat, -100, (s64)"/dev/fb0", O_RDWR, 0);
\t\t\t\tlong n = 1440L * 3200L * 4L, i;
\t\t\t\ts64 mp;

\t\t\t\tput("[fbbars fb0=");
\t\t\t\tputn(fd);
\t\t\t\tif (fd >= 0) {
\t\t\t\t\tmp = sc6(SYS_mmap, 0, n, 3, 1, fd, 0);
\t\t\t\t\tput(" mmap=");
\t\t\t\t\tputn(mp);
\t\t\t\t\tif (mp > 0 || mp < -4096) {
\t\t\t\t\t\tu32 *p = (u32 *)mp;
\t\t\t\t\t\tlong y, x, bar;

\t\t\t\t\t\tfor (y = 0; y < 3200; y++) {
\t\t\t\t\t\t\tfor (x = 0; x < 1440; x++) {
\t\t\t\t\t\t\t\tbar = (x * 8) / 1440;
\t\t\t\t\t\t\t\tp[y * 1440 + x] = (bar & 1) ? 0xffffffffu : 0xff000000u;
\t\t\t\t\t\t\t}
\t\t\t\t\t\t}
\t\t\t\t\t\tput(" bars8");
\t\t\t\t\t}
\t\t\t\t\tsc1(SYS_close, fd);
\t\t\t\t}
\t\t\t\tput("]\\r\\n");
''' + anchor

s = s.replace(anchor, block, 1)
open(dst, 'w', encoding='utf-8').write(s)
print('init_p179.c: 加好 fbbars')
