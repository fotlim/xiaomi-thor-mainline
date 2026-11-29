/*
 * probe126: 为什么 p121/p123/p125 里"打开目录"全失败？
 * 把 mount/openat 的返回值（内核直接返回 -errno）写成文本报告落盘。
 *
 * Android 侧读回：
 *   dd if=/dev/block/sda bs=4096 skip=12032 count=1 2>/dev/null | strings
 */
typedef unsigned long u64;
typedef unsigned int u32;
typedef long s64;

static inline s64 sc1(s64 n, s64 a)
{
	register s64 x8 asm("x8") = n;
	register s64 x0 asm("x0") = a;
	asm volatile("svc #0" : "+r"(x0) : "r"(x8) : "memory");
	return x0;
}
static inline s64 sc2(s64 n, s64 a, s64 b)
{
	register s64 x8 asm("x8") = n;
	register s64 x0 asm("x0") = a;
	register s64 x1 asm("x1") = b;
	asm volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1) : "memory");
	return x0;
}
static inline s64 sc3(s64 n, s64 a, s64 b, s64 c)
{
	register s64 x8 asm("x8") = n;
	register s64 x0 asm("x0") = a;
	register s64 x1 asm("x1") = b;
	register s64 x2 asm("x2") = c;
	asm volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2) : "memory");
	return x0;
}
static inline s64 sc4(s64 n, s64 a, s64 b, s64 c, s64 d)
{
	register s64 x8 asm("x8") = n;
	register s64 x0 asm("x0") = a;
	register s64 x1 asm("x1") = b;
	register s64 x2 asm("x2") = c;
	register s64 x3 asm("x3") = d;
	asm volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2), "r"(x3) : "memory");
	return x0;
}
static inline s64 sc5(s64 n, s64 a, s64 b, s64 c, s64 d, s64 e)
{
	register s64 x8 asm("x8") = n;
	register s64 x0 asm("x0") = a;
	register s64 x1 asm("x1") = b;
	register s64 x2 asm("x2") = c;
	register s64 x3 asm("x3") = d;
	register s64 x4 asm("x4") = e;
	asm volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2), "r"(x3), "r"(x4) : "memory");
	return x0;
}

#define SYS_mkdir      34
#define SYS_mount      40
#define SYS_openat     56
#define SYS_close      57
#define SYS_getdents64 61
#define SYS_read       63
#define SYS_write      64
#define SYS_fsync      82
#define SYS_lseek      62
#define SYS_nanosleep  101

#define O_RDONLY    0
#define O_WRONLY    1
#define O_RDWR      2

static char rep[4096];
static long rl;
static long ts[2];

static void slp(long sec)
{
	ts[0] = sec;
	ts[1] = 0;
	sc2(SYS_nanosleep, (s64)ts, 0);
}

static void ap(const char *s)
{
	while (*s && rl < 4000)
		rep[rl++] = *s++;
}

static void apn(s64 v)
{
	char b[24];
	int i = 0, j;

	if (v < 0) {
		ap("-");
		v = -v;
	}
	do {
		b[i++] = '0' + (v % 10);
		v /= 10;
	} while (v && i < 20);
	for (j = i - 1; j >= 0; j--)
		if (rl < 4000)
			rep[rl++] = b[j];
}

static void nl(void)
{
	if (rl < 4000)
		rep[rl++] = '\n';
}

/* 试一种 flag 打开目录，报告返回值 + getdents 条数 */
static void trydir(const char *path, long flags)
{
	static char db[2048];
	s64 fd, n;
	int cnt = 0;

	ap(path);
	ap(" flags=");
	apn(flags);
	ap(" -> ");
	fd = sc4(SYS_openat, -100, (s64)path, flags, 0);
	apn(fd);
	if (fd >= 0) {
		n = sc3(SYS_getdents64, fd, (s64)db, 2048);
		ap(" getdents=");
		apn(n);
		if (n > 0) {
			long off = 0;

			while (off < n) {
				unsigned short reclen = *(unsigned short *)(db + off + 16);
				char *nm = db + off + 19;

				if (nm[0] != '.')
					cnt++;
				off += reclen;
			}
		}
		ap(" entries=");
		apn(cnt);
		sc1(SYS_close, fd);
	}
	nl();
}

void _start(void)
{
	s64 r;
	int i;

	for (i = 0; i < 4096; i++)
		rep[i] = 0;
	rl = 0;

	ap("# p126 dir-open test\n");
	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc2(SYS_mkdir, (s64)"/sys", 0755);

	r = sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	ap("mount devtmpfs -> ");
	apn(r);
	nl();
	r = sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);
	ap("mount proc -> ");
	apn(r);
	nl();
	r = sc5(SYS_mount, (s64)"sysfs", (s64)"/sys", (s64)"sysfs", 0, 0);
	ap("mount sysfs -> ");
	apn(r);
	nl();

	slp(6);

	trydir("/dev", 0);
	trydir("/dev", 0x10000);
	trydir("/dev", 0x20000);
	trydir("/sys", 0x10000);
	trydir("/sys/class", 0x10000);
	trydir("/sys/class/udc", 0x10000);
	trydir("/proc", 0x10000);

	/* /dev/sda 是不是普通文件打开就行 */
	{
		s64 fd = sc4(SYS_openat, -100, (s64)"/dev/sda", 2, 0);

		ap("/dev/sda O_RDWR -> ");
		apn(fd);
		nl();
		if (fd >= 0)
			sc1(SYS_close, fd);
	}

	/* 顺便把 /proc/mounts 前 400 字节吐出来 */
	{
		s64 fd = sc4(SYS_openat, -100, (s64)"/proc/mounts", 0, 0);

		ap("--- /proc/mounts ---\n");
		if (fd >= 0) {
			s64 n = sc3(SYS_read, fd, (s64)(rep + rl), 400);

			if (n > 0)
				rl += n;
			sc1(SYS_close, fd);
		} else {
			ap("(no /proc/mounts)\n");
		}
		nl();
	}

	/* 落盘 */
	{
		long len = (rl + 4095) & ~4095L;
		s64 fd = sc4(SYS_openat, -100, (s64)"/dev/sda", 2, 0);

		if (fd >= 0) {
			if (sc3(SYS_lseek, fd, 49283072L, 0) >= 0) {
				sc3(SYS_write, fd, (s64)rep, len);
				sc1(SYS_fsync, fd);
			}
			sc1(SYS_close, fd);
		}
	}

	{
		s64 fd = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", 1, 0);

		if (fd >= 0)
			sc3(SYS_write, fd, (s64)"b", 1);
	}
	for (;;)
		slp(3600);
}