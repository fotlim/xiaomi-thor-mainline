/*
 * 探针26：全自动上报，不需要拍照
 *
 * 判决位（权重 10/20/40，和值唯一）：
 *   b0 = 日志里还有 "1d87000.phy: deferred"            -> 权重 10
 *   b1 = /dev/sda 能打开（UFS 出块设备了）              -> 权重 20
 *   b2 = 日志里还有 "ldo9: devm_regulator_register() failed" -> 权重 40
 *
 * 在 T = 20 + 10*b0 + 20*b1 + 40*b2 秒时向 /proc/sysrq-trigger 写 "c"，
 * 触发内核 panic；panic=10 会在 10 秒后走 machine_restart 硬重启
 * （用户态 reboot() 会死锁，panic 这条路径不会）。
 *
 * 于是复位时刻 ≈ T + 10 + 启动开销，用 /proc/uptime 反推即可解码。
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
#define SYS_write     64
#define SYS_nanosleep 101
#define SYS_syslog    116

#define O_RDONLY  0
#define O_WRONLY  1
#define SYSLOG_ACTION_READ_ALL 3

#define KLOG_MAX  (192 * 1024)
#define MOFF_MAX  4096
#define SHOW      40

static char klog[KLOG_MAX];
static int moff[MOFF_MAX];

static const char *KW_LOG[] = {
	"rpmh", "regulat", "ldo", "8350", "8450", "ufs", "phy", "scsi",
	"block", "sda", "deferred", "failed", "error", "clk", "rcg",
};
#define N_KW_LOG (int)(sizeof(KW_LOG) / sizeof(KW_LOG[0]))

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

static int has_kw(const char *line, int len)
{
	int k, i, j;

	for (k = 0; k < N_KW_LOG; k++) {
		const char *w = KW_LOG[k];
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

static int find_str(const char *buf, int n, const char *needle)
{
	int nl = 0, i, j;

	while (needle[nl])
		nl++;
	for (i = 0; i + nl <= n; i++) {
		for (j = 0; j < nl; j++)
			if (buf[i + j] != needle[j])
				break;
		if (j == nl)
			return 1;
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

void _start(void)
{
	s64 total, fd;
	int i, s0, cnt = 0, first;
	int b0, b1, b2, T;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc5(SYS_mount, (s64)"devtmpfs", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);

	slp(30);

	total = sc4(SYS_syslog, SYSLOG_ACTION_READ_ALL, (s64)klog, KLOG_MAX - 1, 0);
	if (total < 0)
		total = 0;
	klog[(int)total] = 0;

	b0 = find_str(klog, (int)total, "1d80000.phy") ? 1 : 0;
	b1 = (sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDONLY, 0) >= 0) ? 1 : 0;
	b2 = find_str(klog, (int)total, "ldo9: devm_regulator_register() failed") ? 1 : 0;

	emit_str("\n@@@ THOR P26 @@@\n");

	s0 = 0;
	for (i = 0; i < (int)total; i++) {
		if (klog[i] != '\n')
			continue;
		if (has_kw(&klog[s0], i - s0)) {
			moff[cnt % MOFF_MAX] = s0;
			cnt++;
		}
		s0 = i + 1;
	}
	emit_str("matched ");
	emit_num(cnt);
	emit_str("\n");
	first = cnt - SHOW;
	if (first < 0)
		first = 0;
	for (i = first; i < cnt; i++) {
		int k = moff[i % MOFF_MAX];
		int e = k;

		while (e < (int)total && klog[e] != '\n')
			e++;
		if (e < (int)total)
			e++;
		emit(&klog[k], e - k);
	}

	/* 只编码「UFS 块设备在不在」这一位，且两个取值间隔 160 秒，消除固定开销的影响 */
	T = 40 + 160 * b1;
	emit_str("--- b0(phy_defer)=");
	emit_num(b0);
	emit_str(" b1(sda)=");
	emit_num(b1);
	emit_str(" b2(ldo9_fail)=");
	emit_num(b2);
	emit_str(" panic_at=");
	emit_num(T);
	emit_str("s ---\n");

	{
		int rest = T - 30;

		if (rest > 0)
			slp(rest);
	}

	/* 触发 panic，走 panic=10 的硬重启路径 */
	fd = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);
	if (fd >= 0)
		sc3(SYS_write, fd, (s64)"c", 1);

	for (;;)
		slp(3600);
}