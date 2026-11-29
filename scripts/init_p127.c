/*
 * probe127: 目录/mount 诊断，**每走一步就把报告刷一块到磁盘**
 *           （这样卡死时，磁盘上最后一屏就是"走到哪了"）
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
	while (*s && rl < 3800)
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
		if (rl < 3800)
			rep[rl++] = b[j];
}

static void nl(void)
{
	if (rl < 3800)
		rep[rl++] = '\n';
}

static void flush(void)
{
	s64 fd;

	fd = sc4(SYS_openat, -100, (s64)"/dev/sda", 2, 0);
	if (fd < 0) {
		ap("!! /dev/sda open fail\n");
		return;
	}
	if (sc3(SYS_lseek, fd, 49283072L, 0) >= 0) {
		sc3(SYS_write, fd, (s64)rep, 4096);
		sc1(SYS_fsync, fd);
	}
	sc1(SYS_close, fd);
}

static void step(const char *tag, s64 v)
{
	ap(tag);
	ap(" -> ");
	apn(v);
	nl();
	flush();
}

void _start(void)
{
	int i;

	for (i = 0; i < 4096; i++)
		rep[i] = 0;
	rl = 0;

	ap("# p127 step trace\n");
	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc2(SYS_mkdir, (s64)"/sys", 0755);
	flush();

	step("mount devtmpfs", sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0));
	step("mount proc", sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0));
	step("mount sysfs", sc5(SYS_mount, (s64)"sysfs", (s64)"/sys", (s64)"sysfs", 0, 0));
	step("slp6 start", 0);
	slp(6);
	step("slp6 done", 0);

	step("open /dev", sc4(SYS_openat, -100, (s64)"/dev", 0, 0));
	step("open /dev(0x10000)", sc4(SYS_openat, -100, (s64)"/dev", 0x10000, 0));
	step("open /sys/class", sc4(SYS_openat, -100, (s64)"/sys/class", 0, 0));
	step("open /sys/class(0x10000)", sc4(SYS_openat, -100, (s64)"/sys/class", 0x10000, 0));
	step("open /dev/sda", sc4(SYS_openat, -100, (s64)"/dev/sda", 2, 0));
	step("open /proc/mounts", sc4(SYS_openat, -100, (s64)"/proc/mounts", 0, 0));

	/* getdents 单独试 */
	{
		static char db[2048];
		s64 fd, n;

		fd = sc4(SYS_openat, -100, (s64)"/dev", 0, 0);

		ap("getdents /dev fd=");
		apn(fd);
		if (fd >= 0) {
			ap(" -> ");
			n = sc3(SYS_getdents64, fd, (s64)db, 2048);
			apn(n);
			sc1(SYS_close, fd);
		}
		nl();
		flush();
	}

	ap("DONE\n");
	flush();

	{
		s64 fd = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", 1, 0);

		if (fd >= 0)
			sc3(SYS_write, fd, (s64)"b", 1);
	}
	for (;;)
		slp(3600);
}