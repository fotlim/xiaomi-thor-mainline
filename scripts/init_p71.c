/*
 * probe71: why is pstore/ramoops not registered?
 *
 * Silent sysfs only probe, nothing touches the UFS.
 *
 * Checks (each one is just openat()):
 *   a) /sys/bus/platform/drivers/ramoops         -> driver registered
 *   b) /sys/bus/platform/devices/a7000000.ramoops -> DT node became a device
 *   c) /sys/fs/pstore                             -> pstore fs registered
 *
 * Encoding (20 s apart, measured delay = T + ~20.6 s):
 *   T = 100 + 20*a + 40*b + 80*c
 *   -> T=100 none, 120 driver only, 140 device only,
 *      160 driver+device, 180 pstore(sysfs) only,
 *      200 driver+pstore, 220 device+pstore, 240 all three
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
#define SYS_write     64
#define SYS_nanosleep 101

#define O_RDONLY 0
#define O_WRONLY 1
#define O_DIRECTORY 00200000

static void slp(long sec)
{
	static long ts[2];

	ts[0] = sec;
	ts[1] = 0;
	sc2(SYS_nanosleep, (s64)ts, 0);
}

static int exists(const char *path)
{
	s64 fd = sc4(SYS_openat, -100, (s64)path, O_RDONLY | O_DIRECTORY, 0);

	if (fd < 0)
		return 0;
	sc1(SYS_close, fd);
	return 1;
}

static void kmsg(const char *s, int len)
{
	s64 fd = sc4(SYS_openat, -100, (s64)"/dev/kmsg", O_WRONLY, 0);

	if (fd < 0)
		return;
	sc3(SYS_write, fd, (s64)s, len);
	sc1(SYS_close, fd);
}

void _start(void)
{
	s64 n, T;
	int a, b, c;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc5(SYS_mount, (s64)"devtmpfs", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc2(SYS_mkdir, (s64)"/sys", 0755);
	sc5(SYS_mount, (s64)"sysfs", (s64)"/sys", (s64)"sysfs", 0, 0);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);

	slp(25);

	kmsg("PROBE71 sys\n", 12);

	a = exists("/sys/bus/platform/drivers/ramoops");
	b = exists("/sys/bus/platform/devices/a7000000.ramoops");
	c = exists("/sys/fs/pstore");

	T = 100 + 20 * a + 40 * b + 80 * c;

	{
		int rest = (int)T - 25;

		if (rest > 0)
			slp(rest);
	}
	n = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);
	if (n >= 0)
		sc3(SYS_write, n, (s64)"b", 1);

	for (;;)
		slp(3600);
}