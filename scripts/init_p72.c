/*
 * probe72: is the hang about WRITE, or about MULTI-SECTOR transfers?
 *
 * The known pattern written from Android sits at byte offset 41943040
 * (mtdoops + 8 MiB), 4096 bytes of repeating u32 0x5aa5c33c.  Any prefix
 * of that region therefore matches the pattern too.
 *
 * We read 512 -> 1024 -> 2048 -> 4096 bytes, each time verifying the bytes.
 * The first size that fails (error, short read, mismatch) stops the ladder.
 *
 * Encoding:
 *   T=60    512-byte read failed (or missing device)
 *   T=120   512 ok, 1024 failed
 *   T=180   1024 ok, 2048 failed
 *   T=240   2048 ok, 4096 failed/hung-marked
 *   T=330   all four sizes read back correctly
 *
 * If a read actually HANGS the loader watchdog (420 s) reboots instead,
 * which makes "hangs" and "fails" distinguishable by the measured delay.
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

#define PAT_OFF 41943040L
#define MAGIC   0x5aa5c33cu

static u32 buf[1024];
static char z[1];

static void slp(long sec)
{
	static long ts[2];

	ts[0] = sec;
	ts[1] = 0;
	sc2(SYS_nanosleep, (s64)ts, 0);
}

static void kmsg(const char *s, int len)
{
	s64 fd = sc4(SYS_openat, -100, (s64)"/dev/kmsg", O_WRONLY, 0);

	if (fd < 0)
		return;
	sc3(SYS_write, fd, (s64)s, len);
	sc1(SYS_close, fd);
}

/* 0 on success, negative on failure */
static int read_ok(s64 size)
{
	s64 fd, n;
	int i, words;

	fd = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDONLY, 0);
	if (fd < 0)
		return -1;
	if (sc3(SYS_lseek, fd, PAT_OFF, SEEK_SET) < 0) {
		sc1(SYS_close, fd);
		return -2;
	}
	n = sc3(SYS_read, fd, (s64)buf, size);
	sc1(SYS_close, fd);
	if (n != size)
		return -3;

	words = (int)(size / 4);
	for (i = 0; i < words; i++)
		if (buf[i] != MAGIC)
			return -4;
	return 0;
}

void _start(void)
{
	s64 n, T, last;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc5(SYS_mount, (s64)"devtmpfs", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);

	slp(25);

	kmsg("PROBE72 ladder\n", 16);

	last = 0;
	if (read_ok(512) == 0) {
		last = 512;
		if (read_ok(1024) == 0) {
			last = 1024;
			if (read_ok(2048) == 0) {
				last = 2048;
				if (read_ok(4096) == 0)
					last = 4096;
			}
		}
	}

	switch ((int)last) {
	case 0:
		T = 60;
		break;
	case 512:
		T = 120;
		break;
	case 1024:
		T = 180;
		break;
	case 2048:
		T = 240;
		break;
	default:
		T = 330;
		break;
	}

	{
		int rest = (int)T - 25;

		if (rest > 0)
			slp(rest);
	}
	n = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);
	if (n >= 0)
		sc3(SYS_write, n, (s64)"c", 1);

	for (;;)
		slp(3600);
}