/*
 * 探针11：读 /sys/kernel/debug/devices_deferred，把 4 个判断编进重启时刻。
 *
 *   bit0 = 清单非空
 *   bit1 = 清单里出现 "ufshc"（UFS 主机在 defer）
 *   bit2 = 清单里出现 "phy@1d8000" 或 "1d8000"（UFS PHY 在 defer）
 *   bit3 = 清单里出现 "clock-controller@100000" 或 "gcc"（gcc 在 defer）
 *
 *   重启时刻 d = 10 + 4*bitmask  ->  10..70 秒，每档间隔 4 秒，抗抖动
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

static char buf[16384];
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

static void mount_fs(const char *src, const char *tgt, const char *type)
{
	sc4(SYS_mount, (s64)src, (s64)tgt, (s64)type, 0);
}

/* 在 buf[0..total) 里找子串 */
static int has(const char *pat)
{
	int i, j;

	for (i = 0; i < total; i++) {
		for (j = 0; pat[j] && buf[i + j] == pat[j]; j++)
			if (i + j >= total)
				return 0;
		if (!pat[j])
			return 1;
	}
	return 0;
}

void _start(void)
{
	s64 fd, r;
	int wait, bits = 0, d;

	/* 等 deferred probe 多跑几轮 */
	for (wait = 0; wait < 20; wait++)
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

	if (total > 0)
		bits |= 1;
	if (has("ufshc"))
		bits |= 2;
	if (has("1d8000") || has("qmp-ufs"))
		bits |= 4;
	if (has("clock-controller@100000"))
		bits |= 8;

	d = 10 + 4 * bits;
	slp(d);
	sc4(SYS_reboot, 0xfee1dead, 672274793, 0x01234567, 0);
	for (;;)
		slp(3600);
}