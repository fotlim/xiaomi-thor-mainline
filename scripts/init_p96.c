/*
 * probe96: is printk itself still able to append records?
 *
 * /dev/kmsg ends at seq 326 and lseek(330) fails, so nothing new has been
 * logged since ~0.23 s even though the kernel obviously keeps running (UFS
 * reads/writes work, init runs).  Either every later printk is being dropped,
 * or nothing calls printk.
 *
 * Test: write our own record via /dev/kmsg, then read the buffer back and look
 * for it.
 *
 *   T=60    our own record came back  -> printk storage works
 *   T=120   our record did NOT come back -> printk storage is wedged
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

#define O_RDONLY   0
#define O_WRONLY   1
#define O_NONBLOCK 2048

static char text[16384];

static void slp(long sec)
{
	static long ts[2];

	ts[0] = sec;
	ts[1] = 0;
	sc2(SYS_nanosleep, (s64)ts, 0);
}

/* scan text for needle */
static int has(const char *needle, int nlen, s64 n)
{
	int i, j;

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
	s64 fd, n, T, total = 0, wr = -1;
	const char *mark = "PROBE96MARK";
	int found = 0;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);

	slp(12);

	/* write our own record */
	wr = -1;
	fd = sc4(SYS_openat, -100, (s64)"/dev/kmsg", O_WRONLY, 0);
	if (fd >= 0) {
		wr = sc3(SYS_write, fd, (s64)mark, 11);
		sc1(SYS_close, fd);
	}

	slp(2);

	/* read it back */
	fd = sc4(SYS_openat, -100, (s64)"/dev/kmsg", O_RDONLY | O_NONBLOCK, 0);
	if (fd < 0) {
		T = 180;
		goto done;
	}
	while (total < 16000) {
		n = sc3(SYS_read, fd, (s64)(text + total), 4000);
		if (n <= 0)
			break;
		total += n;
	}
	sc1(SYS_close, fd);

	if (total > 0)
		found = has(mark, 11, total);

	if (wr < 0)
		T = 180;		/* write to /dev/kmsg itself failed */
	else if (found)
		T = 60;			/* wrote and read it back */
	else
		T = 120;		/* write reported ok but record never readable */

done:
	{
		int rest = (int)T - 14;

		if (rest > 0)
			slp(rest);
	}
	n = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);
	if (n >= 0)
		sc3(SYS_write, n, (s64)"b", 1);

	for (;;)
		slp(3600);
}