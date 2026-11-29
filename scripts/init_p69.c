/*
 * probe69: find out WHICH scsi command hangs on write+fsync.
 *
 * Plan:
 *   1. mount devtmpfs/sysfs/proc
 *   2. wait 20s for UFS enumeration
 *   3. /proc/sys/dev/scsi/logging_level = -1   (log every scsi command)
 *   4. /proc/sys/kernel/hung_task_timeout_secs = 20
 *   5. one 4096-byte write at byte offset 41943040 on /dev/sda
 *      (= mtdoops partition start 65536*512 + 8 MiB, inside the
 *       backed-up region, safe to dirty)
 *   6. fsync -> expected to hang; kernel then dumps the stuck command
 *      and a Call trace to fbcon
 *
 * Silent fallback codes, only reached if nothing actually hangs:
 *   T=45   /dev/sda missing
 *   T=75   write() failed
 *   T=135  write ok, fsync() failed
 *   T=180  write + fsync both ok
 *
 * If the run hangs, the loader watchdog (WD) reboots the phone.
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

#define O_WRONLY 1
#define O_RDWR   2
#define SEEK_SET 0

#define WR_OFF 41943040L	/* mtdoops + 8 MiB */

static u32 buf[1024];		/* 4096 bytes */
static char kbuf[64];

static void slp(long sec)
{
	static long ts[2];

	ts[0] = sec;
	ts[1] = 0;
	sc2(SYS_nanosleep, (s64)ts, 0);
}

/* write a short ascii string to a file, best effort */
static void put(const char *path, const char *s, int len)
{
	s64 fd;

	fd = sc4(SYS_openat, -100, (s64)path, O_WRONLY, 0);
	if (fd < 0)
		return;
	sc3(SYS_write, fd, (s64)s, len);
	sc1(SYS_close, fd);
}

static void kmsg(const char *s, int len)
{
	put("/dev/kmsg", s, len);
}

void _start(void)
{
	s64 fd, n, T;
	int i;
	long long v;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc5(SYS_mount, (s64)"devtmpfs", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc2(SYS_mkdir, (s64)"/sys", 0755);
	sc5(SYS_mount, (s64)"sysfs", (s64)"/sys", (s64)"sysfs", 0, 0);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);

	slp(20);

	kmsg("PROBE69 enter\n", 14);

	put("/proc/sys/dev/scsi/logging_level", "-1", 2);
	put("/proc/sys/kernel/hung_task_timeout_secs", "20", 2);
	put("/proc/sys/kernel/hung_task_check_count", "1000", 4);

	kmsg("PROBE69 logging on\n", 19);

	for (i = 0; i < 1024; i++)
		buf[i] = 0x5aa5c33cu;

	fd = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDWR, 0);
	if (fd < 0) {
		T = 45;
		goto done;
	}

	n = sc3(SYS_lseek, fd, WR_OFF, SEEK_SET);
	if (n < 0) {
		sc1(SYS_close, fd);
		T = 75;
		goto done;
	}

	kmsg("PROBE69 writing\n", 16);

	n = sc3(SYS_write, fd, (s64)buf, 4096);
	if (n <= 0) {
		sc1(SYS_close, fd);
		T = 75;
		goto done;
	}

	kmsg("PROBE69 write ok, fsync\n", 24);

	v = sc1(SYS_fsync, fd);
	sc1(SYS_close, fd);

	if (v < 0)
		T = 135;
	else
		T = 180;

done:
	/* burn down to the chosen T, then force a panic whose timing is the code */
	{
		int rest = (int)T - 20;

		if (rest > 0)
			slp(rest);
	}
	n = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);
	if (n >= 0)
		sc3(SYS_write, n, (s64)"c", 1);

	for (;;)
		slp(3600);
}