/*
 * probe99: heartbeat logger -- find out EXACTLY when the freeze happens.
 *
 * Every 2 s we write an incrementing counter into one UFS sector (and fsync),
 * for 26 ticks (8 s .. 60 s), then reboot.  After the reboot we read that
 * sector back: the last counter value tells us the last moment the system was
 * still alive.
 *
 *   last counter = 0        -> died before the first heartbeat (8 s)
 *   last counter = n        -> froze between (8 + 2n) and (10 + 2n) seconds
 *   last counter = 26       -> no freeze during 60 s
 *
 * Written to mtdoops + 15 MiB (last slot tail).  Android's own mtdoops rotates
 * through the partition, but one reboot advances it by a single slot, so this
 * value survives long enough to be read back.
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

#define HB_COUNT 3
static const s64 HB_OFF[HB_COUNT] = {
	49283072L,	/* mtdoops + 15 MiB  */
	45613056L,	/* mtdoops + 13 MiB  */
	41943040L + 2097152L	/* mtdoops + 10 MiB + 2 MiB = 12 MiB */
};
#define NTICK   26
#define STEP_S  2

static u32 beat[4];

static void slp(long sec)
{
	static long ts[2];

	ts[0] = sec;
	ts[1] = 0;
	sc2(SYS_nanosleep, (s64)ts, 0);
}

/* one heartbeat: counter + a checksum word */
static int heartbeat(int value)
{
	s64 fd, n;

	beat[0] = 0x54485258u;		/* "THRX" magic */
	beat[1] = (u32)value;
	beat[2] = (u32)value ^ 0xa5a5a5a5u;
	beat[3] = 0;

	fd = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDWR, 0);
	if (fd < 0)
		return -1;
	if (sc3(SYS_lseek, fd, HB_OFF, SEEK_SET) < 0) {
		sc1(SYS_close, fd);
		return -1;
	}
	n = sc3(SYS_write, fd, (s64)beat, 16);
	if (n != 16) {
		sc1(SYS_close, fd);
		return -1;
	}
	n = sc1(SYS_fsync, fd);
	sc1(SYS_close, fd);
	return n < 0 ? -1 : 0;
}

void _start(void)
{
	s64 n, T;
	int i;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);

	slp(8);

	/* clear the marker first, so a stale value cannot fool us */
	beat[0] = 0;
	beat[1] = 0;
	beat[2] = 0;
	beat[3] = 0;
	{
		s64 fd = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDWR, 0);

		if (fd >= 0) {
			if (sc3(SYS_lseek, fd, HB_OFF, SEEK_SET) >= 0)
				sc3(SYS_write, fd, (s64)beat, 16);
			sc1(SYS_fsync, fd);
			sc1(SYS_close, fd);
		}
	}

	for (i = 1; i <= NTICK; i++) {
		if (heartbeat(i) < 0)
			break;
		slp(STEP_S);
	}

	/* stay a little longer, then reboot */
	T = 8 + NTICK * STEP_S + 4;	/* ~64 s */
	{
		int rest = (int)T - 8 - NTICK * STEP_S;

		if (rest > 0)
			slp(rest);
	}

	n = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);
	if (n >= 0)
		sc3(SYS_write, n, (s64)"b", 1);

	for (;;)
		slp(3600);
}