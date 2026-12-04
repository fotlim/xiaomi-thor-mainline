#!/usr/bin/env python3
# add_ls.py: 给 console 加 ls（getdents64），方便验证 sysfs 设备
src = '/mnt/f/thor/work/dts-mainline/scripts/init_p180.c'
dst = '/mnt/f/thor/work/dts-mainline/scripts/init_p181.c'
s = open(src, encoding='utf-8').read()
s = s.replace('probe180: p179 +  + fbck（读回 framebuffer 校验和）',
              'probe181: p180 + ls/getdents64')

anchor = '\t\t\t} else if (seq(line, "fbck")) {\n'
assert anchor in s, 'anchor'

block = '''\t\t\t} else if (seq(line, "ls")) {
\t\t\t\t/* ls <path>：列目录（getdents64） */
\t\t\t\tconst char *larg = arg;
\t\t\t\ts64 fd;
\t\t\t\tstatic char buf[4096];
\t\t\t\tlong n;
\t\t\t\ts64 pos = 0;

\t\t\t\twhile (*larg == ' ') larg++;
\t\t\t\tif (!*larg) larg = "/";
\t\t\t\tfd = sc4(SYS_openat, -100, (s64)larg, O_RDONLY, 0);
\t\t\t\tput("[ls ");
\t\t\t\tput(larg);
\t\t\t\tput(" fd=");
\t\t\t\tputn(fd);
\t\t\t\tput("]\\r\\n");
\t\t\t\tif (fd >= 0) {
\t\t\t\t\tfor (;;) {
\t\t\t\t\t\tstruct linux_dirent64 *d;
\t\t\t\t\t\tlong i = 0;

\t\t\t\t\t\tn = sc3(SYS_getdents64, fd, (s64)buf, sizeof(buf));
\t\t\t\t\t\tif (n <= 0) break;
\t\t\t\t\t\twhile (i < n) {
\t\t\t\t\t\t\td = (struct linux_dirent64 *)(buf + i);
\t\t\t\t\t\t\tput("  ");
\t\t\t\t\t\t\tput(d->d_name);
\t\t\t\t\t\t\tput("\\r\\n");
\t\t\t\t\t\t\ti += d->d_reclen;
\t\t\t\t\t\t}
\t\t\t\t\t}
\t\t\t\t\tsc1(SYS_close, fd);
\t\t\t\t}
\t\t\t\tput("[end]\\r\\n");
''' + anchor

s = s.replace(anchor, block, 1)

# 需要 linux_dirent64 定义
if 'struct linux_dirent64' not in s.split('} else if (seq(line, "ls"))')[0]:
    s = s.replace('static void put(const char *s)',
                  '''struct linux_dirent64 {
\tu64 d_ino;
\ts64 d_off;
\tunsigned short d_reclen;
\tunsigned char d_type;
\tchar d_name[];
};

static void put(const char *s)''', 1)

open(dst, 'w', encoding='utf-8').write(s)
print('init_p181.c: 加好 ls')