/*
 * probe76: do the three mounts actually succeed?
 *
 * If sysfs failed to mount, every /sys check in probe71/probe75 was a false
 * negative -- and strings proved ramoops/pstore ARE compiled in.
 *
 *   a = mount devtmpfs ok
 *   b = mount sysfs    ok
 *   c = mount proc     ok
 *   d = /proc/self/mountinfo read ok and contains "sysfs"
 *
 *   T = 60 + 20*a + 40*b + 80*c + 160*d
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

static char text[8192];

static void slp(long sec)
{
	static long ts[2];

	ts[0] = sec;
	ts[1] = 0;
	sc2(SYS_nanosleep, (s64)ts, 0);
}

static int file_has(const char *path, const char *needle, int nlen)
{
	s64 fd, n;
	int i, j;

	fd = sc4(SYS_openat, -100, (s64)path, O_RDONLY, 0);
	if (fd < 0)
		return 0;
	n = sc3(SYS_read, fd, (s64)text, 8000);
	sc1(SYS_close, fd);
	if (n <= 0 || n < nlen)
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
	s64 n, T, r1, r2, r3;
	int a, b, c, d;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc2(SYS_mkdir, (s64)"/sys", 0755);
	sc2(SYS_mkdir, (s64)"/proc", 0755);

	r1 = sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	r2 = sc5(SYS_mount, (s64)"sys", (s64)"/sys", (s64)"sysfs", 0, 0);
	r3 = sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);

	a = (r1 == 0);
	b = (r2 == 0);
	c = (r3 == 0);

	slp(15);

	d = file_has("/proc/self/mountinfo", "sysfs", 5);

	T = 60 + 20 * a + 40 * b + 80 * c + 160 * d;

	{
		int rest = (int)T - 15;

		if (rest > 0)
			slp(rest);
	}
	n = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);
	if (n >= 0)
		sc3(SYS_write, n, (s64)"b", 1);

	for (;;)
		slp(3600);
}