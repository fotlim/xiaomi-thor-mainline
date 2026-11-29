/*
 * probe78: bisect which sysfs directory open hangs.
 *
 * p71 checked /sys/bus/platform/drivers/ramoops + /sys/fs/pstore and finished
 * fine.  p77 added /sys/kernel and /sys/bus/platform/drivers and hung even
 * with a 45 s settle time.  So one of those two is the blocking one.
 *
 *   T=60    /sys/kernel missing (sysfs itself broken)
 *   T=90    /sys/kernel ok, /sys/bus/platform/drivers missing
 *   T=120   both ok
 *
 * Short watchdog (200 s) so a hang returns in ~3.5 min.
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
#define SYS_write     64
#define SYS_nanosleep 101

#define O_RDONLY 0
#define O_WRONLY 1
#define O_DIRECTORY 00200000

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

void _start(void)
{
	s64 n, T;
	int a, b;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc2(SYS_mkdir, (s64)"/sys", 0755);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc5(SYS_mount, (s64)"sys", (s64)"/sys", (s64)"sysfs", 0, 0);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);

	slp(30);

	a = exists("/sys/kernel");
	if (!a) {
		T = 60;
		goto done;
	}

	b = exists("/sys/bus/platform/drivers");
	if (!b) {
		T = 90;
		goto done;
	}

	T = 120;

done:
	{
		int rest = (int)T - 30;

		if (rest > 0)
			slp(rest);
	}
	n = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);
	if (n >= 0)
		sc3(SYS_write, n, (s64)"b", 1);

	for (;;)
		slp(3600);
}