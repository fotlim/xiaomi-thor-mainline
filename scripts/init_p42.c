/*
 * 探针42：把上一次开机存进 ramoops 的控制台/panic 日志打印到屏幕上。
 *
 * 这样崩溃现场就不需要掐时间拍照了 —— 下一次开机会把上一次的日志
 * 完整打出来，画面上停很久（看门狗 30 分钟）。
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
#define SYS_read      63
#define SYS_write     64
#define SYS_nanosleep 101

#define O_RDONLY 0
#define FILE_MAX (256 * 1024)
#define SHOW     40

static char fbuf[FILE_MAX];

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

/* 打印 buffer 里最后 show 行 */
static int tail_lines(char *buf, int n, int show)
{
	int i, cnt = 0, start = 0, k;
	int offs[512];

	buf[n] = 0;
	for (i = 0; i < n; i++) {
		if (buf[i] != '\n')
			continue;
		if (cnt < 512)
			offs[cnt] = start;
		cnt++;
		start = i + 1;
	}
	/* 只保留最后一屏 */
	k = cnt - show;
	if (k < 0)
		k = 0;
	for (i = k; i < cnt && i < k + show; i++) {
		int s = (i < 512) ? offs[i] : 0;
		int e = s;

		while (e < n && buf[e] != '\n')
			e++;
		if (e < n)
			e++;
		emit(&buf[s], e - s);
	}
	return cnt;
}

static s64 show_file(const char *path, const char *label)
{
	s64 fd, n;

	emit_str(label);
	fd = sc4(SYS_openat, -100, (s64)path, O_RDONLY, 0);
	if (fd < 0) {
		emit_str(" open ret=");
		emit_num(fd);
		emit_str("\n");
		return fd;
	}
	n = sc3(SYS_read, fd, (s64)fbuf, FILE_MAX - 1);
	sc1(SYS_close, fd);
	if (n <= 0) {
		emit_str(" empty n=");
		emit_num(n);
		emit_str("\n");
		return n;
	}
	emit_str(" bytes=");
	emit_num(n);
	emit_str(" (tail)\n");
	tail_lines(fbuf, (int)n, SHOW);
	return n;
}

void _start(void)
{
	s64 m1;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc5(SYS_mount, (s64)"devtmpfs", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc2(SYS_mkdir, (s64)"/fs", 0755);
	sc2(SYS_mkdir, (s64)"/fs/pstore", 0755);
	m1 = sc5(SYS_mount, (s64)"pstore", (s64)"/fs/pstore", (s64)"pstore", 0, 0);

	/* 等一会儿，让 ramoops 完成注册、pstore 记录就位 */
	slp(4);

	emit_str("\n### THOR P42: pstore of previous boot ###\n");
	emit_str("mount pstore ret=");
	emit_num(m1);
	emit_str("\n");

	show_file("/fs/pstore/dmesg-ramoops-0", "=== dmesg-ramoops-0 ===");
	show_file("/fs/pstore/console-ramoops-0", "=== console-ramoops-0 ===");
	show_file("/fs/pstore/dmesg-ramoops-1", "=== dmesg-ramoops-1 ===");

	emit_str("### end P42 ###\n");

	/*
	 * 关键：把 console loglevel 压到 0。
	 * 本内核开机约 20 秒会崩溃，如果不压制，panic 的一大段回溯会把我们
	 * 刚打出来的内容覆盖掉，人就没法拍了。压到 0 之后屏幕就定在这里。
	 */
	{
		s64 fd;

		sc2(SYS_mkdir, (s64)"/proc", 0755);
		sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);
		fd = sc4(SYS_openat, -100, (s64)"/proc/sys/kernel/printk", 1, 0);
		if (fd >= 0) {
			sc3(SYS_write, fd, (s64)"0 0 0 0\n", 8);
			sc1(SYS_close, fd);
		}
	}

	for (;;)
		slp(3600);
}