/*
 * 探针15：等内核彻底打完日志（~25 秒）之后，再往屏幕上打三段精选信息：
 *   ① 过滤后的 dmesg 尾部   （clk / clock / tcxo / xo / gpll / rpmh / regulator / supply / defer / fail / error）
 *   ② clk_summary 里 xo / tcxo / gpll / ufs / rpmh 相关行（看时钟到底开没开）
 *   ③ /sys/debug/devices_deferred 名单（最重要，放最后保证在屏幕底部）
 *
 * 一屏约 165 行，所以三段各自限量，保证全部落在同一屏里。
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
#define FILE_MAX  (96 * 1024)
#define OUT_CHUNK 2048
#define MOFF_MAX  512		/* 记住命中行的起始偏移，只打最后 DLOG_MAX 行 */

static char klog[KLOG_MAX];
static char filebuf[FILE_MAX];
static char outbuf[OUT_CHUNK];
static int moff[MOFF_MAX];

static const char *KW_LOG[] = {
	"clk", "clock", "tcxo", "gpll", "rpmh", "regulators",
	"supply", "supplier", "defer", "fail", "error", "unable",
	"dwc3", "ufs", "phy", "timeout", "aop", "bcm", "voter",
	"interconnect", "pinctrl",
};
#define N_KW_LOG (int)(sizeof(KW_LOG) / sizeof(KW_LOG[0]))

static const char *KW_CLK[] = {
	"tcxo", "xo_", "gpll", "ufs", "rpmh", "bi_"
};
#define N_KW_CLK (int)(sizeof(KW_CLK) / sizeof(KW_CLK[0]))

#define DLOG_MAX 70
#define CLK_MAX  70
#define DEF_MAX_L 60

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

static void emit_num(int v)
{
	char num[12];
	int k = 0, t;

	if (v == 0) {
		num[k++] = '0';
	} else {
		while (v) {
			num[k++] = (char)('0' + v % 10);
			v /= 10;
		}
		for (t = 0; t < k / 2; t++) {
			char c = num[t];

			num[t] = num[k - 1 - t];
			num[k - 1 - t] = c;
		}
	}
	emit(num, k);
}

/* 把 filebuf[0..n) 里命中 KW 的行打出来，最多 maxlines 行 */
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
		int k;

		if (i < first)
			continue;
		k = moff[i % MOFF_MAX];
		/* 找出该行长度 */
		{
			int e = k;

			while (e < n && buf[e] != '\n')
				e++;
			if (e < n)
				e++;
			emit(&buf[k], e - k);
			printed++;
		}
	}
	return cnt;
}

void _start(void)
{
	int n, fd, total;

	/* ① 等：deferred probe / sync_state 那批消息大约 12.3 秒才停，等到 25 秒稳妥 */
	slp(25);

	emit_str("\n######## THOR P15 ########\n");
	sc2(SYS_mkdir, (s64)"/dbg", 0755);
	sc5(SYS_mount, (s64)"none", (s64)"/dbg", (s64)"debugfs", 0, 0);

	/* ② dmesg 过滤尾部 */
	total = (int)sc4(SYS_syslog, SYSLOG_ACTION_READ_ALL, (s64)klog, KLOG_MAX, 0);
	if (total < 0)
		total = 0;
	emit_str("--- dmesg(tail) ---\n");
	n = dump_filtered(klog, total, KW_LOG, N_KW_LOG, DLOG_MAX);
	emit_str("--- dmesg matched ");
	emit_num(n);
	emit_str(" shown ");
	emit_num(n > DLOG_MAX ? DLOG_MAX : n);
	emit_str(" ---\n");

	/* ③ clk_summary 精选 */
	fd = sc4(SYS_openat, -100, (s64)"/dbg/clk/clk_summary", O_RDONLY, 0);
	if (fd < 0) {
		emit_str("--- clk_summary: open failed ---\n");
	} else {
		n = (int)sc3(SYS_read, fd, (s64)filebuf, FILE_MAX - 1);
		sc1(SYS_close, fd);
		if (n <= 0) {
			emit_str("--- clk_summary: empty ---\n");
		} else {
			emit_str("--- clk ---\n");
			dump_filtered(filebuf, n, KW_CLK, N_KW_CLK, CLK_MAX);
			emit_str("--- clk end ---\n");
		}
	}

	/* ④ deferred 名单（放最后 = 屏幕最底部） */
	emit_str("--- deferred ---\n");
	fd = sc4(SYS_openat, -100, (s64)"/dbg/devices_deferred", O_RDONLY, 0);
	if (fd < 0) {
		emit_str("(open failed)\n");
	} else {
		n = (int)sc3(SYS_read, fd, (s64)filebuf, FILE_MAX - 1);
		sc1(SYS_close, fd);
		if (n <= 0) {
			emit_str("(empty)\n");
		} else {
			filebuf[n] = 0;
			emit(filebuf, n);
		}
	}
	emit_str("######## end P15 ########\n");

	for (;;)
		slp(3600);
}