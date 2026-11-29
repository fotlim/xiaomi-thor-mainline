/*
 * 探针62：先关掉写缓存（write through），再写 4096 字节，验证能否真正落盘
 *
 * 静默编码：
 *   T=45   写 write_cache 失败（或打不开）
 *   T=75   open /dev/sda 失败
 *   T=105  write 失败
 *   T=135  写入成功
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
#define SYS_nanosleep 101

#define O_RDWR   2
#define SEEK_SET 0

#define MTDOOPS_BASE  (65536ULL * 512ULL)	/* 32 MiB */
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
	s64 fd, n, lr, wc;
	int T, i;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc5(SYS_mount, (s64)"devtmpfs", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc2(SYS_mkdir, (s64)"/sys", 0755);
	sc5(SYS_mount, (s64)"sysfs", (s64)"/sys", (s64)"sysfs", 0, 0);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);

	slp(20);

	/* 关写缓存 */
	wc = -1;
	fd = sc4(SYS_openat, -100, (s64)"/sys/block/sda/queue/write_cache", 1, 0);
	if (fd >= 0) {
		wc = sc3(SYS_write, fd, (s64)"write through", 13);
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
	buf[9] = '2';

	fd = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDWR, 0);
	lr = -1;
	n = -1;
	if (fd >= 0) {
		lr = sc3(SYS_lseek, fd, (s64)LOG_OFF, SEEK_SET);
		if (lr >= 0)
			n = sc3(SYS_write, fd, (s64)buf, 4096);
		sc1(SYS_close, fd);
	}

	if (wc <= 0)
		T = 45;
	else if (fd < 0)
		T = 75;
	else if (n != 4096)
		T = 105;
	else
		T = 135;

	{
		int rest = T - 20;

		if (rest > 0)
			slp(rest);
	}
	n = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", 1, 0);
	if (n >= 0)
		sc3(SYS_write, n, (s64)"c", 1);

	for (;;)
		slp(3600);
}