/*
 * probe90: write to the UFS EARLY, before the freeze window.
 *
 * Every freeze so far hit after ~30 s.  UFS is already usable at 8 s (an
 * earlier probe read sector 0 fine at 8 s).  If the "write hangs" is really
 * the same late freeze, then writing at 8 s should succeed.
 *
 * Writes 4096 bytes of repeating 0xa5c33c5a at byte offset 44040192
 * (mtdoops + 10 MiB, inside the backed-up region) then fsync.
 *
 *   T=30    open(O_RDWR) failed
 *   T=60    write() failed / short
 *   T=90    write ok, fsync returned an error
 *   T=120   write + fsync both succeeded
 *   watchdog 130 if fsync hangs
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
#define SYS_write     64
#define SYS_fsync     82
#define SYS_nanosleep 101

#define O_RDWR   2
#define O_WRONLY 1
#define SEEK_SET 0

#define WR_OFF 44040192L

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
	int i;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);

	slp(8);

	for (i = 0; i < 1024; i++)
		buf[i] = 0xa5c33c5au;

	fd = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDWR, 0);
	if (fd < 0) {
		T = 30;
		goto done;
	}
	if (sc3(SYS_lseek, fd, WR_OFF, SEEK_SET) < 0) {
		sc1(SYS_close, fd);
		T = 30;
		goto done;
	}
	n = sc3(SYS_write, fd, (s64)buf, 4096);
	if (n != 4096) {
		sc1(SYS_close, fd);
		T = 60;
		goto done;
	}
	n = sc1(SYS_fsync, fd);
	sc1(SYS_close, fd);
	if (n < 0) {
		T = 90;
		goto done;
	}
	T = 120;

done:
	{
		int rest = (int)T - 8;

		if (rest > 0)
			slp(rest);
	}
	n = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);
	if (n >= 0)
		sc3(SYS_write, n, (s64)"b", 1);

	for (;;)
		slp(3600);
}