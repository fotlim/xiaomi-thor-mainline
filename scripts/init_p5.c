/*
 * 探针5：把内核日志回放到控制台（fbcon）后**永久停住**，不重启。
 * 目的：屏幕定格在日志末尾，用户可以在任意时间拍照。
 *       配合 loader ACT=3（不启动看门狗核），设备不会自己复位。
 */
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

#define SYS_openat    56
#define SYS_close     57
#define SYS_write     64
#define SYS_nanosleep 101
#define SYS_syslog    116

#define O_WRONLY 1
#define LOG_MAX  (384 * 1024)

static char logbuf[LOG_MAX];

static void slp(long sec)
{
	static long ts[2];

	ts[0] = sec;
	ts[1] = 0;
	sc2(SYS_nanosleep, (s64)ts, 0);
}

static s64 op(const char *p, int flag)
{
	return sc4(SYS_openat, -100, (s64)p, flag, 0);
}

static void puts_to(s64 fd, const char *s)
{
	int n = 0;

	while (s[n])
		n++;
	if (n)
		sc3(SYS_write, fd, (s64)s, (s64)n);
}

void _start(void)
{
	static const char *tty_paths[2] = { "/dev/tty0", "/dev/console" };
	s64 fd = -1;
	s64 got;
	int i;

	got = sc4(SYS_syslog, 3 /* READ_ALL */, (s64)logbuf, LOG_MAX, 0);

	for (i = 0; i < 2; i++) {
		fd = op(tty_paths[i], O_WRONLY);
		if (fd >= 0)
			break;
	}

	if (fd >= 0) {
		static const char banner[] =
			"\n\n==== THOR: kernel log replay (tail) ====\n";
		static const char tail[] =
			"\n==== END OF KERNEL LOG (device halted on purpose) ====\n";

		puts_to(fd, banner);
		if (got > 0) {
			int n = (int)got;

			if (n > LOG_MAX)
				n = LOG_MAX;
			sc3(SYS_write, fd, (s64)logbuf, (s64)n);
		}
		puts_to(fd, tail);
		sc1(SYS_close, fd);
	}

	/* 永久停住（不重启），屏幕内容一直保留 */
	for (;;)
		slp(3600);
}