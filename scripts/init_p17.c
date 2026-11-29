/*
 * 探针17：验证「删掉 regulators-1/ldo9 + clk_ignore_unused」之后的效果
 *
 * 与 p16 的区别：
 *   - 打印全部命中行（不再砍掉最前面 29 行，那里面正是 ldo9 失败的原因）
 *   - mount 的返回值也打出来，debugfs 到底挂没挂一目了然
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
#define OUT_CHUNK 2048
#define MOFF_MAX  2048

static char klog[KLOG_MAX];
static char filebuf[FILE_MAX];
static char outbuf[OUT_CHUNK];
static int moff[MOFF_MAX];

static const char *KW_LOG[] = {
	"rpmh", "regulat", "supply", "supplier", "ldo", "8350", "8450",
	"deferred probe pending", "sync_state", "rcg", "didn't update",
	"probe with driver", "failed", "error", "vreg",
};
#define N_KW_LOG (int)(sizeof(KW_LOG) / sizeof(KW_LOG[0]))

static const char *KW_CLK[] = { "tcxo", "xo_", "gpll", "ufs" };
#define N_KW_CLK (int)(sizeof(KW_CLK) / sizeof(KW_CLK[0]))

static const char *KW_REG[] = { "8350", "8450", "bob" };
#define N_KW_REG (int)(sizeof(KW_REG) / sizeof(KW_REG[0]))

#define DLOG_MAX 128
#define CLK_MAX  30
#define REG_MAX  40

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
	int off = 0;

	while (off < n) {
		int chunk = n - off;

		if (chunk > OUT_CHUNK)
			chunk = OUT_CHUNK;
		sc3(SYS_write, 1, (s64)(p + off), (s64)chunk);
		off += chunk;
	}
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
	if (neg) {
		emit("-", 1);
	}
	emit(num, k);
}

static int dump_filtered(char *buf, int n, const char **kw, int nkw, int maxlines)
{
	int i, start = 0, cnt = 0, printed = 0, first;

	buf[n] = 0;
	for (i = 0; i < n; i++) {
		if (buf[i] != '\n')
			continue;
		if (has_kw(&buf[start], i - start, kw, nkw)) {
			moff[cnt % MOFF_MAX] = start;
			cnt++;
		}
		start = i + 1;
	}
	first = cnt - maxlines;
	for (i = 0; i < cnt && printed < maxlines; i++) {
		int k, e;

		if (i < first)
			continue;
		k = moff[i % MOFF_MAX];
		e = k;
		while (e < n && buf[e] != '\n')
			e++;
		if (e < n)
			e++;
		emit(&buf[k], e - k);
		printed++;
	}
	return cnt;
}

static s64 dump_file(const char *path, const char **kw, int nkw, int maxlines)
{
	s64 fd;
	int n;

	fd = sc4(SYS_openat, -100, (s64)path, O_RDONLY, 0);
	if (fd < 0)
		return fd;
	n = (int)sc3(SYS_read, fd, (s64)filebuf, FILE_MAX - 1);
	sc1(SYS_close, fd);
	if (n <= 0)
		return -2;
	dump_filtered(filebuf, n, kw, nkw, maxlines);
	return 0;
}

void _start(void)
{
	s64 n, fd, mret, total;

	slp(25);

	emit_str("\n%%%% THOR P17 %%%%\n");

	sc2(SYS_mkdir, (s64)"/dbg", 0755);
	mret = sc5(SYS_mount, (s64)"none", (s64)"/dbg", (s64)"debugfs", 0, 0);
	emit_str("mount debugfs ret=");
	emit_num(mret);
	emit_str("\n");

	total = sc4(SYS_syslog, SYSLOG_ACTION_READ_ALL, (s64)klog, KLOG_MAX, 0);
	if (total < 0)
		total = 0;

	emit_str("--- dmesg ---\n");
	n = dump_filtered(klog, total, KW_LOG, N_KW_LOG, DLOG_MAX);
	emit_str("--- matched ");
	emit_num(n);
	emit_str(" (shown ");
	emit_num(n > DLOG_MAX ? DLOG_MAX : n);
	emit_str(") ---\n");

	emit_str("--- clk ---\n");
	n = dump_file("/dbg/clk/clk_summary", KW_CLK, N_KW_CLK, CLK_MAX);
	if (n < 0) {
		emit_str("clk_summary ret=");
		emit_num(n);
		emit_str("\n");
	}

	emit_str("--- reg ---\n");
	n = dump_file("/dbg/regulator/regulator_summary", KW_REG, N_KW_REG, REG_MAX);
	if (n < 0) {
		emit_str("reg_summary ret=");
		emit_num(n);
		emit_str("\n");
	}

	emit_str("--- deferred ---\n");
	fd = sc4(SYS_openat, -100, (s64)"/dbg/devices_deferred", O_RDONLY, 0);
	if (fd < 0) {
		emit_str("open ret=");
		emit_num(fd);
		emit_str("\n");
	} else {
		n = sc3(SYS_read, fd, (s64)filebuf, FILE_MAX - 1);
		sc1(SYS_close, fd);
		if (n <= 0) {
			emit_str("(empty, n=");
			emit_num(n);
			emit_str(")\n");
		} else {
			filebuf[n] = 0;
			emit(filebuf, (int)n);
		}
	}
	emit_str("%%%% end P17 %%%%\n");

	for (;;)
		slp(3600);
}