/*
 * 探针37：读出 ufs_qcom_init 里带编号的失败步骤（THORSTEP n），
 * 用 panic 时刻上报，完全不需要拍照。
 *
 * 编码：
 *   若 /dev/sda 存在            -> T = 200  (UFS 起来了)
 *   否则若日志里有 THORSTEP n    -> T = 40 + 6*n
 *   否则                        -> T = 40   (说明失败不在这几个步骤里)
 *
 * 复位时刻 ≈ T + 10.6 秒（panic=10 + 少量开销）。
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
#define SHOW      38

static char klog[KLOG_MAX];
static int moff[MOFF_MAX];

static const char *KW_LOG[] = {
	"1d84000", "1d80000", "ufshc", "ufs_qcom", "ufshcd", "THORSTEP",
	"scsi", "sda", "deferred", "failed", "error",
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

/* 找最后一次出现的 "THORSTEP N"，返回 N；没有则 -1 */
static int find_step(const char *buf, int n)
{
	const char *needle = "THORSTEP ";
	int nl = 9, i, j, best = -1;

	for (i = 0; i + nl < n; i++) {
		for (j = 0; j < nl; j++)
			if (buf[i + j] != needle[j])
				break;
		if (j != nl)
			continue;
		{
			int v = 0, k = i + nl;

			while (k < n && buf[k] >= '0' && buf[k] <= '9') {
				v = v * 10 + (buf[k] - '0');
				k++;
			}
			if (k > i + nl)
				best = v;
		}
	}
	return best;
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
	int step, hasdev, T;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc5(SYS_mount, (s64)"devtmpfs", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);

	slp(35);

	total = sc4(SYS_syslog, SYSLOG_ACTION_READ_ALL, (s64)klog, KLOG_MAX - 1, 0);
	if (total < 0)
		total = 0;
	klog[(int)total] = 0;

	step = find_step(klog, (int)total);
	hasdev = (sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDONLY, 0) >= 0) ? 1 : 0;

	emit_str("\n@@@ THOR P37 @@@\n");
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

	emit_str("--- step=");
	emit_num(step);
	emit_str(" sda=");
	emit_num(hasdev);
	emit_str(" ---\n");

	if (hasdev)
		T = 200;
	else if (step > 0)
		T = 40 + 6 * step;
	else
		T = 40;

	emit_str("--- panic_at=");
	emit_num(T);
	emit_str(" ---\n@@@ end P37 @@@\n");

	{
		int rest = T - 35;

		if (rest > 0)
			slp(rest);
	}

	fd = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);
	if (fd >= 0)
		sc3(SYS_write, fd, (s64)"c", 1);

	for (;;)
		slp(3600);
}