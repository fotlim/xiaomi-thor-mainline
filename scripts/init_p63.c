/*
 * 探针63：禁用 UFS 运行时挂起后再「写 + fsync」
 *
 * 静默编码：
 *   T=45   写 power/control 失败
 *   T=75   open /dev/sda 失败
 *   T=105  write 失败
 *   T=125  fsync 失败
 *   T=145  全部成功（写 4096 且 fsync 通过）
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
#define SEEK_SET 0

#define MTDOOPS_BASE  (65536ULL * 512ULL)
#define LOG_OFF       (MTDOOPS_BASE + 8388608ULL)

static unsigned char buf[4096];

static void slp(long sec)
{
	static long ts[2];

	ts[0] = sec;
	ts[1] = 0;
	sc2(SYS_nanosleep, (s64)ts, 0);
}

void _start(void)
{
	s64 fd, n, lr, pc, fr;
	int T, i;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc5(SYS_mount, (s64)"devtmpfs", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc2(SYS_mkdir, (s64)"/sys", 0755);
	sc5(SYS_mount, (s64)"sysfs", (s64)"/sys", (s64)"sysfs", 0, 0);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);

	slp(15);

	/* 关掉 UFS 的运行时挂起 */
	pc = -1;
	fd = sc4(SYS_openat, -100, (s64)"/sys/bus/platform/devices/1d84000.ufshc/power/control", 1, 0);
	if (fd >= 0) {
		pc = sc3(SYS_write, fd, (s64)"on", 2);
		sc1(SYS_close, fd);
	}

	for (i = 0; i < 4096; i++)
		buf[i] = 0;
	{
		const char *m = "THORLOG1";

		for (i = 0; i < 8; i++)
			buf[i] = (unsigned char)m[i];
	}
	buf[8] = 'S';
	buf[9] = '3';

	fd = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDWR, 0);
	lr = -1;
	n = -1;
	fr = -1;
	if (fd >= 0) {
		lr = sc3(SYS_lseek, fd, (s64)LOG_OFF, SEEK_SET);
		if (lr >= 0)
			n = sc3(SYS_write, fd, (s64)buf, 4096);
		if (n == 4096)
			fr = sc1(SYS_fsync, fd);
		sc1(SYS_close, fd);
	}

	if (pc <= 0)
		T = 45;
	else if (fd < 0)
		T = 75;
	else if (n != 4096)
		T = 105;
	else if (fr < 0)
		T = 125;
	else
		T = 145;

	{
		int rest = T - 15;

		if (rest > 0)
			slp(rest);
	}
	n = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", 1, 0);
	if (n >= 0)
		sc3(SYS_write, n, (s64)"c", 1);

	for (;;)
		slp(3600);
}