/*
 * probe70: does the mainline UFS read path return CORRECT bytes?
 *
 * Precondition (done from Android with the vendor kernel):
 *   dd if=pattern.bin of=/dev/block/sda15 bs=4096 seek=2048
 *   i.e. 4096 bytes of repeating u32 0x5aa5c33c at byte offset
 *        65536*512 + 8 MiB = 41943040 on /dev/sda
 *   Android-side readback md5 = 56406b8feb6e59cb37dcdaa439ad573f
 *
 * Here we read that exact offset twice and compare every u32.
 *
 *   T=45    /dev/sda missing
 *   T=75    lseek failed
 *   T=135   read failed (n <= 0)
 *   T=180   short read (n != 4096)
 *   T=210   full read but bytes DO NOT match the pattern
 *   T=265   first read matches, second read does not  (unstable)
 *   T=330   both reads match exactly                 (read path is GOOD)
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

#define PAT_OFF  41943040L	/* mtdoops + 8 MiB */
#define MAGIC    0x5aa5c33cu

static u32 buf[1024];
static char msg[16];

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

/* 1 if all 1024 words equal MAGIC */
static int check(void)
{
	int i;

	for (i = 0; i < 1024; i++)
		if (buf[i] != MAGIC)
			return 0;
	return 1;
}

static s64 read_chunk(s64 off, s64 size)
{
	s64 fd, n;

	fd = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDONLY, 0);
	if (fd < 0)
		return -1000;
	if (sc3(SYS_lseek, fd, off, SEEK_SET) < 0) {
		sc1(SYS_close, fd);
		return -2000;
	}
	n = sc3(SYS_read, fd, (s64)buf, size);
	sc1(SYS_close, fd);
	return n;
}

void _start(void)
{
	s64 n, T, ok1, ok2;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc5(SYS_mount, (s64)"devtmpfs", (s64)"/dev", (s64)"devtmpfs", 0, 0);

	slp(25);

	kmsg("PROBE70 rt\n", 12);

	/* --- first read --- */
	n = read_chunk(PAT_OFF, 4096);
	if (n == -1000) {
		T = 45;
		goto done;
	}
	if (n == -2000) {
		T = 75;
		goto done;
	}
	if (n <= 0) {
		T = 135;
		goto done;
	}
	if (n != 4096) {
		T = 180;
		goto done;
	}
	ok1 = check();

	/* --- second read, same offset --- */
	{
		int i;

		for (i = 0; i < 1024; i++)
			buf[i] = 0xdeadbeefu;
	}
	n = read_chunk(PAT_OFF, 4096);
	if (n <= 0) {
		T = 180;
		goto done;
	}
	if (n != 4096) {
		T = 180;
		goto done;
	}
	ok2 = check();

	if (!ok1 && !ok2)
		T = 210;
	else if (ok1 && ok2)
		T = 330;
	else
		T = 265;

done:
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