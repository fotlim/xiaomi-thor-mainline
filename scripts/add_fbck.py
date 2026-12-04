#!/usr/bin/env python3
# add_fbck.py: 给 console 加 fbck（读回 framebuffer 前 1MB 的校验和 + 前 8 个像素）
src = '/mnt/f/thor/work/dts-mainline/scripts/init_p179.c'
dst = '/mnt/f/thor/work/dts-mainline/scripts/init_p180.c'
s = open(src, encoding='utf-8').read()
s = s.replace('probe179: p178 + fbbars（黑白竖条，只用亮度测试）',
              'probe180: p179 +  + fbck（读回 framebuffer 校验和）')

anchor = '\t\t\t} else if (seq(line, "fbbars")) {\n'
assert anchor in s, 'anchor'

block = '''\t\t\t} else if (seq(line, "fbck")) {
\t\t\t\t/* fbck：读回 framebuffer，打印前 8 个像素 + 前 1MB 的异或校验和 */
\t\t\t\ts64 fd = sc4(SYS_openat, -100, (s64)"/dev/fb0", O_RDWR, 0);
\t\t\t\tlong n = 1440L * 3200L * 4L;
\t\t\t\ts64 mp;

\t\t\t\tput("[fbck fb0=");
\t\t\t\tputn(fd);
\t\t\t\tif (fd >= 0) {
\t\t\t\t\tmp = sc6(SYS_mmap, 0, n, 3, 1, fd, 0);
\t\t\t\t\tif (mp > 0 || mp < -4096) {
\t\t\t\t\t\tu32 *p = (u32 *)mp;
\t\t\t\t\t\tu32 ck = 0;
\t\t\t\t\t\tlong i, k;

\t\t\t\t\t\tput(" px:");
\t\t\t\t\t\tfor (k = 0; k < 8; k++) {
\t\t\t\t\t\t\tputhex(p[k * 180]);
\t\t\t\t\t\t\tput(" ");
\t\t\t\t\t\t}
\t\t\t\t\t\tfor (i = 0; i < (1L << 18); i++)
\t\t\t\t\t\t\tck ^= p[i];
\t\t\t\t\t\tput(" ck=");
\t\t\t\t\t\tputhex(ck);
\t\t\t\t\t}
\t\t\t\t\tsc1(SYS_close, fd);
\t\t\t\t}
\t\t\t\tput("]\\r\\n");
''' + anchor

hexfn = '''static void puthex(u32 v)
{
	char b[11];
	int i;

	b[0] = '0'; b[1] = 'x';
	for (i = 0; i < 8; i++) {
		u32 d = (v >> ((7 - i) * 4)) & 0xf;

		b[2 + i] = d < 10 ? '0' + d : 'a' + d - 10;
	}
	b[10] = 0;
	put(b);
}

'''
s = s.replace('static void putn(s64 v)', hexfn + 'static void putn(s64 v)', 1)
s = s.replace(anchor, block, 1)
open(dst, 'w', encoding='utf-8').write(s)
print('init_p180.c: 加好 fbck')