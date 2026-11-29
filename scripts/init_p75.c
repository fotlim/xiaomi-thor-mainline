/*
 * probe75: is pstore even compiled in, and is sysfs usable at all?
 *
 * Checks:
 *   a) /sys/class/block/sda exists        -> sysfs mount works
 *   b) /proc/filesystems contains "pstore" -> pstore fs registered in kernel
 *   c) /sys/bus/platform/drivers/ramoops   -> ramoops platform driver bound
 *
 *   T = 100 + 20*a + 40*b + 80*c
 *   T=100 nothing, 120 sysfs only, 140 pstore-fs only, 160 sysfs+pstore,
 *   180 ramoops only, 200 sysfs+ramoops, 220 pstore+ramoops, 240 all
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

#define SYS_mkdir     34
#define SYS_mount     40
#define SYS_openat    56
#define SYS_close     57
#define SYS_read      63
#define SYS_write     64
#define SYS_nanosleep 101

#define O_RDONLY 0
#define O_WRONLY 1
#define O_DIRECTORY 00200000

static char text[8192];

static void slp(long sec)
{
	static long ts[2];

	ts[0] = sec;
	ts[1] = 0;
	sc2(SYS_nanosleep, (s64)ts, 0);
}

static int exists(const char *path)
{
	s64 fd = sc4(SYS_openat, -100, (s64)path, O_RDONLY | O_DIRECTORY, 0);

	if (fd < 0)
		return 0;
	sc1(SYS_close, fd);
	return 1;
}

/* read a whole small file and look for needle */
static int file_has(const char *path, const char *needle, int nlen)
{
	s64 fd, n;
	int i, j;

	fd = sc4(SYS_openat, -100, (s64)path, O_RDONLY, 0);
	if (fd < 0)
		return 0;
	n = sc3(SYS_read, fd, (s64)text, 8000);
	sc1(SYS_close, fd);
	if (n <= 0)
		return 0;
	if (n < nlen)
		return 0;

	for (i = 0; i + nlen <= (int)n; i++) {
		for (j = 0; j < nlen; j++)
			if (text[i + j] != needle[j])
				break;
		if (j == nlen)
			return 1;
	}
	return 0;
}

void _start(void)
{
	s64 n, T;
	int a, b, c;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc5(SYS_mount, (s64)"devtmpfs", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc2(SYS_mkdir, (s64)"/sys", 0755);
	sc5(SYS_mount, (s64)"sysfs", (s64)"/sys", (s64)"sysfs", 0, 0);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);

	slp(25);

	a = exists("/sys/class/block/sda");
	b = file_has("/proc/filesystems", "pstore", 6);
	c = exists("/sys/bus/platform/drivers/ramoops");

	T = 100 + 20 * a + 40 * b + 80 * c;

	{
		int rest = (int)T - 25;

		if (rest > 0)
			slp(rest);
	}
	n = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);
	if (n >= 0)
		sc3(SYS_write, n, (s64)"b", 1);

	for (;;)
		slp(3600);
}