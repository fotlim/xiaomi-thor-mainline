/*
 * probe89: busy-wait by polling clock_gettime(CLOCK_MONOTONIC) through the
 * SYSCALL (not the vDSO, which needs EL0 access to cntvct).
 *
 * p88 proved EL0 cannot read cntpct_el0 here (SIGILL -> "Attempted to kill
 * init" -> panic -> reboot at ~23.6 s).  The syscall path lets the kernel read
 * the timebase for us, and polling needs no timer interrupt, so this should
 * survive the "interrupts stop while idle" freeze.
 *
 *   T = 60 by two 30 s polls
 *   delay ~= 73.6  => polling survived; hrtimer/interrupt loss confirmed
 *   delay ~= 160   => box froze even while spinning
 */
typedef unsigned long u64;
typedef long s64;

struct ts {
	long sec;
	long nsec;
};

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

#define SYS_mkdir        34
#define SYS_mount        40
#define SYS_openat       56
#define SYS_write        64
#define SYS_clock_gettime 113

#define O_WRONLY 1
#define CLOCK_MONOTONIC 1

static void busy_sec(long sec)
{
	struct ts now;

	sc2(SYS_clock_gettime, CLOCK_MONOTONIC, (s64)&now);

	{
		long end_sec = now.sec + sec;
		long end_nsec = now.nsec;

		for (;;) {
			sc2(SYS_clock_gettime, CLOCK_MONOTONIC, (s64)&now);
			if (now.sec > end_sec)
				break;
			if (now.sec == end_sec && now.nsec >= end_nsec)
				break;
		}
	}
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

	for (;;)
		busy_sec(60);
}