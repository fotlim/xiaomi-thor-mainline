/*
 * 探针54：用 O_DIRECT 写 512 字节到 mtdoops +8MB（绕过页缓存，写完即落盘）
 *   T=40   open 失败
 *   T=70   lseek 失败
 *   T=100  write 返回 <=0
 *   T=160  write 写了一半
 *   T=220  完整写入 512 字节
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

#define O_RDWR    2
#define O_DIRECT  0x4000
#define SEEK_SET  0

#define MTDOOPS_BASE  (65536ULL * 512ULL)
#define LOG_OFF       (MTDOOPS_BASE + 8388608ULL)

static unsigned char buf[512] __attribute__((aligned(4096)));

static void slp(long sec)
{
	static long ts[2];

	ts[0] = sec;
	ts[1] = 0;
	sc2(SYS_nanosleep, (s64)ts, 0);
}

static void emit(const char *p, int n)
{
	sc3(SYS_write, 1, (s64)p, (s64)n);
}

static void emit_str(const char *s)
{
	int n = 0;

	while (s[n])
		n++;
	emit(s, n);
}

static void emit_num(s64 v)
{
	char num[24];
	int k = 0, t, neg = 0;

	if (v < 0) {
		neg = 1;
		v = -v;
	}
	if (v == 0) {
		num[k++] = '0';
	} else {
		while (v) {
			num[k++] = (char)('0' + (int)(v % 10));
			v /= 10;
		}
		for (t = 0; t < k / 2; t++) {
			char c = num[t];

			num[t] = num[k - 1 - t];
			num[k - 1 - t] = c;
		}
	}
	if (neg)
		emit("-", 1);
	emit(num, k);
}

void _start(void)
{
	s64 fd, n, lr;
	int T, i;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc5(SYS_mount, (s64)"devtmpfs", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);

	for (i = 0; i < 512; i++)
		buf[i] = 0;
	{
		const char *m = "THORLOG1";

		for (i = 0; i < 8; i++)
			buf[i] = (unsigned char)m[i];
	}
	buf[8] = 0x4e;	/* 'N' */
	buf[9] = 0x32;	/* '2' : p54 marker */

	slp(20);
	emit_str("\n@@@ THOR P54: O_DIRECT write @@@\n");

	fd = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDWR | O_DIRECT, 0);
	emit_str("open=");
	emit_num(fd);

	lr = -1;
	n = -1;
	if (fd >= 0) {
		lr = sc3(SYS_lseek, fd, (s64)LOG_OFF, SEEK_SET);
		if (lr >= 0)
			n = sc3(SYS_write, fd, (s64)buf, 512);
	}
	emit_str(" lseek=");
	emit_num(lr);
	emit_str(" write=");
	emit_num(n);
	emit_str("\n");

	if (fd < 0)
		T = 40;
	else if (lr < 0)
		T = 70;
	else if (n <= 0)
		T = 100;
	else if (n < 512)
		T = 160;
	else
		T = 220;

	/* 成功的话停一小会儿，让设备把缓存刷下去 */
	if (T == 220)
		slp(3);

	if (fd >= 0)
		sc1(SYS_close, fd);

	emit_str("T=");
	emit_num(T);
	emit_str("\n@@@ end P54 @@@\n");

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