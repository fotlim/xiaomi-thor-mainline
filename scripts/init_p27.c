/*
 * 探针27：查 gcc 的 RCG 为什么不肯锁频
 *
 * 打印：
 *   ① dmesg 里含 "clk" 的行（想看 "Not disabling unused clocks" 有没有生效）
 *   ② clk_summary 里 gpll / tcxo / xo / ufs 相关行（看这些时钟的 enable 计数和频率）
 *   ③ devices_deferred
 * 并且把每一步的 open / mount 返回值都打出来，避免又出现「文件到底在哪」的糊涂账。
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
#define SYS_syslog    116

#define O_RDONLY  0
#define SYSLOG_ACTION_READ_ALL 3

#define KLOG_MAX  (192 * 1024)
#define FILE_MAX  (192 * 1024)
#define MOFF_MAX  1024

static char klog[KLOG_MAX];
static char filebuf[FILE_MAX];
static int moff[MOFF_MAX];

static const char *KW_CLK[] = { "gpll", "tcxo", "xo_", "ufs", "bi_" };
#define N_KW_CLK (int)(sizeof(KW_CLK) / sizeof(KW_CLK[0]))

static void slp(long sec)
{
	static long ts[2];

	ts[0] = sec;
	ts[1] = 0;
	sc2(SYS_nanosleep, (s64)ts, 0);
}

static int lc(int c)
{
	return (c >= 'A' && c <= 'Z') ? c + 32 : c;
}

static int has_kw(const char *line, int len, const char **kw, int nkw)
{
	int k, i, j;

	for (k = 0; k < nkw; k++) {
		const char *w = kw[k];
		int wl = 0;

		while (w[wl])
			wl++;
		for (i = 0; i + wl <= len; i++) {
			for (j = 0; j < wl; j++)
				if (lc(line[i + j]) != w[j])
					break;
			if (j == wl)
				return 1;
		}
	}
	return 0;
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

/* 打命中行，最多 max 行 */
static void dump_lines(char *buf, int n, const char **kw, int nkw, int max)
{
	int i, s0 = 0, cnt = 0, printed = 0, first;

	buf[n] = 0;
	for (i = 0; i < n; i++) {
		if (buf[i] != '\n')
			continue;
		if (has_kw(&buf[s0], i - s0, kw, nkw)) {
			moff[cnt % MOFF_MAX] = s0;
			cnt++;
		}
		s0 = i + 1;
	}
	first = cnt - max;
	if (first < 0)
		first = 0;
	for (i = first; i < cnt; i++) {
		int k = moff[i % MOFF_MAX];
		int e = k;

		while (e < n && buf[e] != '\n')
			e++;
		if (e < n)
			e++;
		emit(&buf[k], e - k);
		printed++;
	}
}

static s64 read_file(const char *path, char *fbuf, int maxlen)
{
	s64 fd, n;

	fd = sc4(SYS_openat, -100, (s64)path, O_RDONLY, 0);
	if (fd < 0)
		return fd;
	n = sc3(SYS_read, fd, (s64)fbuf, (s64)maxlen);
	sc1(SYS_close, fd);
	return n;
}

void _start(void)
{
	s64 n, m1, m2, m3;
	int i, s0, cnt = 0;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc5(SYS_mount, (s64)"devtmpfs", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc2(SYS_mkdir, (s64)"/sys", 0755);
	m1 = sc5(SYS_mount, (s64)"sysfs", (s64)"/sys", (s64)"sysfs", 0, 0);
	sc2(SYS_mkdir, (s64)"/sys/kernel", 0755);
	sc2(SYS_mkdir, (s64)"/sys/kernel/debug", 0755);
	m2 = sc5(SYS_mount, (s64)"none", (s64)"/sys/kernel/debug", (s64)"debugfs", 0, 0);
	sc2(SYS_mkdir, (s64)"/dbg", 0755);
	m3 = sc5(SYS_mount, (s64)"none", (s64)"/dbg", (s64)"debugfs", 0, 0);

	slp(30);

	emit_str("\n### THOR P27 ###\n");

	n = sc4(SYS_syslog, SYSLOG_ACTION_READ_ALL, (s64)klog, KLOG_MAX - 1, 0);
	if (n < 0)
		n = 0;
	klog[(int)n] = 0;

	/* ① dmesg 里含 "clk" 的行 */
	{
		static const char *kw[] = { "clk:", "unused clock", "not disabling" };

		emit_str("--- dmesg clk ---\n");
		dump_lines(klog, (int)n, kw, 3, 8);
	}

	emit_str("--- mounts sys=");
	emit_num(m1);
	emit_str(" dbg1=");
	emit_num(m2);
	emit_str(" dbg2=");
	emit_num(m3);
	emit_str("\n");

	/* ② clk_summary */
	emit_str("--- clk_summary ---\n");
	n = read_file("/sys/kernel/debug/clk/clk_summary", filebuf, FILE_MAX - 1);
	if (n < 0) {
		emit_str("open1 ret=");
		emit_num(n);
		emit_str("\n");
		n = read_file("/dbg/clk/clk_summary", filebuf, FILE_MAX - 1);
		if (n < 0) {
			emit_str("open2 ret=");
			emit_num(n);
			emit_str("\n");
			n = 0;
		}
	}
	if (n > 0)
		dump_lines(filebuf, (int)n, KW_CLK, N_KW_CLK, 26);

	/* ③ deferred */
	emit_str("--- deferred ---\n");
	n = read_file("/sys/kernel/debug/devices_deferred", filebuf, FILE_MAX - 1);
	if (n < 0) {
		emit_str("open ret=");
		emit_num(n);
		emit_str("\n");
	} else if (n == 0) {
		emit_str("(empty)\n");
	} else {
		filebuf[n] = 0;
		/* 只打行数，避免太长 */
		s0 = 0;
		for (i = 0; i <= (int)n; i++) {
			if (i == (int)n || filebuf[i] == '\n') {
				if (i > s0) {
					emit(&filebuf[s0], i - s0 + 1);
					cnt++;
					if (cnt > 12)
						break;
				}
				s0 = i + 1;
			}
		}
	}
	emit_str("### end P27 ###\n");

	for (;;)
		slp(3600);
}