/*
 * 探针4：把内核日志回放到控制台（fbcon），让屏幕停在日志末尾，
 *        再用较长停顿给拍照/肉眼阅读留时间，最后重启。
 *
 * 为什么有效：内核日志末尾正好是 late_initcall 的设备探测结果
 * （UFS / PHY / regulator 的失败与 deferred 都在那里）。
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
#define SYS_reboot    142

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

	/* ① 取日志 */
	got = sc4(SYS_syslog, 3 /* READ_ALL */, (s64)logbuf, LOG_MAX, 0);

	/* ② 找一个可写的控制台 */
	for (i = 0; i < 2; i++) {
		fd = op(tty_paths[i], O_WRONLY);
		if (fd >= 0)
			break;
	}

	/* ③ 回放到控制台：屏幕最终停在日志末尾 */
	if (fd >= 0) {
		static const char banner[] =
			"\n\n========== THOR LOG DUMP (first 384KB) ==========\n";
		static const char tail[] =
			"\n========== END OF KERNEL LOG ==========\n";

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

	/* ④ 停 100 秒让屏幕内容留着，然后重启 */
	slp(100);
	sc4(SYS_reboot, 0xfee1dead, 672274793, 0x01234567, 0);
	for (;;)
		slp(3600);
}