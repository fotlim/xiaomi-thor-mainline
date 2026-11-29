/*
 * 探针12：编码 (deferred 项数, 关键 token) 到重启时刻
 *   A = min(项数, 19)
 *   B = bit0: 清单含 "17a00000"(RSC)  |  bit1: 清单含 "1d8000"(UFS PHY)
 *   d = 10 + A + 20*B         （A 与 B 解码：B=(d-10)/20, A=(d-10)%20）
 * 复位延迟 ≈ d + 5 秒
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
#define SYS_nanosleep  101
#define SYS_reboot     142

#define O_RDONLY 0
static char buf[24576];
static volatile int total;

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

static void mount_fs(const char *s, const char *t, const char *ty)
{
	sc4(SYS_mount, (s64)s, (s64)t, (s64)ty, 0);
}

static int has(const char *pat)
{
	int i, j;

	for (i = 0; i < total; i++) {
		for (j = 0; pat[j]; j++) {
			if (i + j >= total || buf[i + j] != pat[j])
				break;
		}
		if (!pat[j])
			return 1;
	}
	return 0;
}

void _start(void)
{
	s64 fd, r;
	int wait, ndev = 0, B = 0, d, i;

	for (wait = 0; wait < 22; wait++)
		slp(1);

	mount_fs("sysfs", "/sys", "sysfs");
	sc3(SYS_mkdirat, -100, (s64)"/sys/kernel/debug", 0755);
	mount_fs("debugfs", "/sys/kernel/debug", "debugfs");

	fd = op("/sys/kernel/debug/devices_deferred", O_RDONLY);
	if (fd >= 0) {
		total = 0;
		while (total < (int)sizeof(buf) - 1) {
			r = sc3(SYS_read, fd, (s64)(buf + total), (s64)(sizeof(buf) - 1 - total));
			if (r <= 0)
				break;
			total += (int)r;
		}
		buf[total] = 0;
		sc1(SYS_close, fd);
	}

	/* 数行数（每行一个设备） */
	for (i = 0; i < total; i++)
		if (buf[i] == '\n')
			ndev++;
	if (ndev > 19)
		ndev = 19;

	if (has("17a00000"))
		B |= 1;
	if (has("1d8000"))
		B |= 2;

	d = 10 + ndev + 20 * B;
	slp(d);
	sc4(SYS_reboot, 0xfee1dead, 672274793, 0x01234567, 0);
	for (;;)
		slp(3600);
}