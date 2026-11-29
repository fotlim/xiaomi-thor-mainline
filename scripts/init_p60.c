/*
 * 探针60：让内核自己报「谁在 UFS 写上面卡住了」
 *
 * 步骤：
 *   1. 把 /proc/sys/kernel/hung_task_timeout_secs 设成 30（默认 120，太久）
 *   2. 对 /dev/sda 的 mtdoops+8MB 做一次 512 字节缓冲写（会返回成功）
 *   3. 关掉文件，然后停住不动
 * 于是约 30~40 秒后内核会打印 "INFO: task ... blocked for more than 30 seconds"
 * 以及完整的调用栈，直接指明卡在哪一层（ufshcd / blk-mq / 回写线程）。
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

#define MTDOOPS_BASE  (65536ULL * 512ULL)
#define LOG_OFF       (MTDOOPS_BASE + 8388608ULL)

static unsigned char buf[512];

static void slp(long sec)
{
	static long ts[2];

	ts[0] = sec;
	ts[1] = 0;
	sc2(SYS_nanosleep, (s64)ts, 0);
}

void _start(void)
{
	s64 fd, n;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc5(SYS_mount, (s64)"devtmpfs", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);

	/* hung task 超时缩短到 30 秒 */
	fd = sc4(SYS_openat, -100, (s64)"/proc/sys/kernel/hung_task_timeout_secs", 1, 0);
	if (fd >= 0) {
		sc3(SYS_write, fd, (s64)"30", 2);
		sc1(SYS_close, fd);
	}

	{
		int i;

		for (i = 0; i < 512; i++)
			buf[i] = 0;
		{
			const char *m = "THORLOG1";

			for (i = 0; i < 8; i++)
				buf[i] = (unsigned char)m[i];
		}
		buf[8] = 'H';
		buf[9] = 'T';
	}

	slp(15);

	fd = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDWR, 0);
	if (fd >= 0) {
		if (sc3(SYS_lseek, fd, (s64)LOG_OFF, SEEK_SET) >= 0)
			n = sc3(SYS_write, fd, (s64)buf, 512);
		sc1(SYS_close, fd);
	}

	/* 停住，让 hung task 检测把现场打出来 */
	for (;;)
		slp(3600);
}