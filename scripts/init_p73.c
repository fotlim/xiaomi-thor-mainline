/*
 * probe73: use sysrq "b" (immediate emergency_restart, NO console output)
 * instead of "c" (panic + full call trace dump).  "c" can itself hang on
 * this box because the trace dump fights the fbcon console.
 *
 * With "b" the reset happens right at T, so delay ~= T + 3 s -- no more
 * 20.6 s panic overhead and no risk of the dump deadlocking.
 *
 * One 512-byte read of the known pattern at mtdoops+8MiB:
 *   T=60     read failed
 *   T=120    read ok, bytes match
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

static u32 buf[128];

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

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc5(SYS_mount, (s64)"devtmpfs", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);

	slp(25);

	/* one 512-byte read of the written pattern */
	{
		int i, ok = 0;

		fd = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDONLY, 0);
		if (fd >= 0) {
			if (sc3(SYS_lseek, fd, PAT_OFF, SEEK_SET) >= 0) {
				n = sc3(SYS_read, fd, (s64)buf, 512);
				if (n == 512) {
					ok = 1;
					for (i = 0; i < 128; i++)
						if (buf[i] != MAGIC)
							ok = 0;
				}
			}
			sc1(SYS_close, fd);
		}
		T = ok ? 120 : 60;
	}

	{
		int rest = (int)T - 25;

		if (rest > 0)
			slp(rest);
	}

	/* immediate restart, no console dump */
	n = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);
	if (n >= 0)
		sc3(SYS_write, n, (s64)"b", 1);

	for (;;)
		slp(3600);
}