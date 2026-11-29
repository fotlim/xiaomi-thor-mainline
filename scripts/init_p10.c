/*
 * 探针10：挂 debugfs，把 /sys/kernel/debug/devices_deferred 的内容
 *          （内核"在等依赖"的设备清单）打到控制台，然后停住。
 * 用途：屏幕短暂可读的窗口里，一屏看清 UFS 到底在等谁。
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

#define SYS_mkdirat    34
#define SYS_mount      40
#define SYS_openat     56
#define SYS_close      57
#define SYS_read       63
#define SYS_write      64
#define SYS_nanosleep  101

#define O_RDONLY 0
#define O_WRONLY 1

static char buf[8192];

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

static void puts_fd(s64 fd, const char *s)
{
	int n = 0;

	while (s[n])
		n++;
	if (n)
		sc3(SYS_write, fd, (s64)s, (s64)n);
}

static void mount_fs(const char *src, const char *tgt, const char *type)
{
	sc4(SYS_mount, (s64)src, (s64)tgt, (s64)type, 0);
}

void _start(void)
{
	s64 tty, fd, r, total = 0;
	int wait;

	/* 等一小会，让 deferred probe 跑起来 */
	for (wait = 0; wait < 12; wait++)
		slp(1);

	mount_fs("sysfs", "/sys", "sysfs");
	sc3(SYS_mkdirat, -100, (s64)"/sys/kernel/debug", 0755);
	mount_fs("debugfs", "/sys/kernel/debug", "debugfs");

	fd = op("/sys/kernel/debug/devices_deferred", O_RDONLY);
	if (fd >= 0) {
		while (total < (s64)sizeof(buf)) {
			r = sc3(SYS_read, fd, (s64)(buf + total), (s64)(sizeof(buf) - total));
			if (r <= 0)
				break;
			total += r;
		}
		sc1(SYS_close, fd);
	}

	tty = op("/dev/tty0", O_WRONLY);
	if (tty < 0)
		tty = op("/dev/console", O_WRONLY);

	if (tty >= 0) {
		puts_fd(tty, "\n\n== THOR: deferred devices ==\n");
		if (total > 0)
			sc3(SYS_write, tty, (s64)buf, total);
		else
			puts_fd(tty, "(none / not readable)\n");
		puts_fd(tty, "\n== END ==\n");
		sc1(SYS_close, tty);
	}

	for (;;)
		slp(3600);
}