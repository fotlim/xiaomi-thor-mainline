/*
 * probe88: replace nanosleep with a register busy-wait (cntpct_el0).
 *
 * Every freeze so far happened while init was merely sleeping, and the
 * softlockup/hardlockup/hung-task detectors never fired -- meaning the kernel
 * stopped getting interrupts entirely.  If the CPU never goes idle and never
 * needs an hrtimer, the box should be able to time things out on its own.
 *
 * EL0 is allowed to read CNTFRQ_EL0 / CNTPCT_EL0 on arm64 (cntkctl_el1 sets
 * EL0PCTEN), so this needs no syscall at all.
 *
 *   T = 60, reached by busy-waiting twice for 30 s.
 *   delay ~= 73.6  => busy-wait survived where nanosleep froze
 *   delay ~= 160   => watchdog, box froze even while spinning
 */
typedef unsigned long u64;
typedef long s64;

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
#define SYS_write     64

#define O_WRONLY 1

static inline u64 rd_cntfrq(void)
{
	u64 v;

	asm volatile("mrs %0, cntfrq_el0" : "=r"(v));
	return v;
}

static inline u64 rd_cntpct(void)
{
	u64 v;

	asm volatile("isb; mrs %0, cntpct_el0" : "=r"(v));
	return v;
}

static void busy_sec(long sec)
{
	u64 freq = rd_cntfrq();
	u64 target = rd_cntpct() + freq * (u64)sec;

	while (rd_cntpct() < target)
		asm volatile("yield" : : : "memory");
}

void _start(void)
{
	s64 n;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);

	busy_sec(30);
	busy_sec(30);

	n = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);
	if (n >= 0)
		sc3(SYS_write, n, (s64)"b", 1);

	/* if sysrq failed, keep spinning so the watchdog still saves us */
	for (;;)
		busy_sec(60);
}