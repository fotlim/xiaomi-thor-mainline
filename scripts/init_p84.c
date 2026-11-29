/*
 * probe84: how many CPUs did the kernel actually bring online?
 *
 * Suspicion: the loader's bare-metal watchdog burns one CPU via PSCI CPU_ON,
 * and if secondary bringup is broken the kernel may end up with very few (or
 * one) CPUs.  On a single online CPU a stopped tick never gets fixed and
 * nanosleep() never expires -- which matches every "freeze while idle" case.
 *
 * Reads /proc/cpuinfo (proven reliable) and counts "processor" lines, then
 * reports IMMEDIATELY with sysrq "b" so a long sleep cannot mask the result.
 *
 *   T = 60           cpuinfo unreadable
 *   T = 40 + 10*n    otherwise, n = number of processors found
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

static char text[16384];

static void slp(long sec)
{
	static long ts[2];

	ts[0] = sec;
	ts[1] = 0;
	sc2(SYS_nanosleep, (s64)ts, 0);
}

/* count non-overlapping occurrences of needle */
static int count_needle(s64 n, const char *needle, int nlen)
{
	int i, j, c = 0;

	for (i = 0; i + nlen <= (int)n; ) {
		for (j = 0; j < nlen; j++)
			if (text[i + j] != needle[j])
				break;
		if (j == nlen) {
			c++;
			i += nlen;
		} else {
			i++;
		}
	}
	return c;
}

void _start(void)
{
	s64 n, T;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);

	slp(10);

	n = -1;
	{
		s64 fd = sc4(SYS_openat, -100, (s64)"/proc/cpuinfo", O_RDONLY, 0);

		if (fd >= 0) {
			n = sc3(SYS_read, fd, (s64)text, 16000);
			sc1(SYS_close, fd);
		}
	}

	if (n <= 0) {
		T = 60;
	} else {
		int c = count_needle(n, "processor", 9);

		T = 20 + 6 * c;
	}

	{
		int rest = (int)T - 10;

		if (rest > 0)
			slp(rest);
	}
	n = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);
	if (n >= 0)
		sc3(SYS_write, n, (s64)"b", 1);

	for (;;)
		slp(3600);
}