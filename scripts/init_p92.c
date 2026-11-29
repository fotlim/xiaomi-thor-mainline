/*
 * probe92: read back the pattern that probe90 wrote+fsynced at 8 s.
 *
 * probe90 (we1/we2) really did write 4096 bytes of repeating 0xa5c33c5a at
 * byte offset 44040192 and fsync successfully.  If the data is now on media,
 * this read must find it -- that would prove UFS write persistence and give us
 * a real log channel (write the kernel log early, read it from Android after).
 *
 *   T=45    /dev/sda missing
 *   T=90    read failed / short
 *   T=150   read ok but bytes DO NOT match  -> not durable
 *   T=210   read ok and matches            -> WRITE IS DURABLE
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
#define SYS_lseek     62
#define SYS_read      63
#define SYS_write     64
#define SYS_nanosleep 101

#define O_RDONLY 0
#define O_WRONLY 1
#define SEEK_SET 0

#define RD_OFF 44040192L
#define MAGIC  0xa5c33c5au

static u32 buf[1024];

static void slp(long sec)
{
	static long ts[2];

	ts[0] = sec;
	ts[1] = 0;
	sc2(SYS_nanosleep, (s64)ts, 0);
}

void _start(void)
{
	s64 fd, n, T;
	int i, ok;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);

	slp(10);

	fd = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDONLY, 0);
	if (fd < 0) {
		T = 45;
		goto done;
	}
	if (sc3(SYS_lseek, fd, RD_OFF, SEEK_SET) < 0) {
		sc1(SYS_close, fd);
		T = 90;
		goto done;
	}
	n = sc3(SYS_read, fd, (s64)buf, 4096);
	sc1(SYS_close, fd);
	if (n != 4096) {
		T = 90;
		goto done;
	}

	ok = 1;
	for (i = 0; i < 1024; i++)
		if (buf[i] != MAGIC)
			ok = 0;

	T = ok ? 210 : 150;

done:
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