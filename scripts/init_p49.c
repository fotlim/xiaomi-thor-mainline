/*
 * 探针49：验证是不是「UFS 运行期自动休眠之后 I/O 就卡死」
 *
 * 流程：睡 8 秒读第 0 扇区 -> 再睡到 35 秒读一次
 * 编码：
 *   T=40   两次都失败
 *   T=100  早读成功、晚读失败   <-- 这就是 autosuspend 的症状
 *   T=220  两次都成功
 *   T=280  早读失败、晚读成功（不太可能）
 *   （如果早读就卡住，则不会 panic，靠看门狗 400 秒兜底）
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
#define SYS_lseek     62
#define SYS_read      63
#define SYS_write     64
#define SYS_nanosleep 101
#define SYS_syslog    116

#define O_RDONLY 0
#define SEEK_SET 0
#define SYSLOG_ACTION_READ_ALL 3

#define KLOG_MAX (96 * 1024)
#define MOFF_MAX 512
#define SHOW     26

static char klog[KLOG_MAX];
static int moff[MOFF_MAX];
static unsigned char secbuf[512];

static const char *KW_LOG[] = {
	"1d84000", "ufshc", "ufs_qcom", "scsi", "sd 0", "sda", "block",
	"deferred", "failed", "error", "suspend", "resume", "runtime",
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

/* 返回读到的字节数，打不开/读失败返回 <=0 */
static s64 read_sector0(void)
{
	s64 fd, n;

	fd = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDONLY, 0);
	if (fd < 0)
		return fd;
	sc3(SYS_lseek, fd, 0, SEEK_SET);
	n = sc3(SYS_read, fd, (s64)secbuf, 512);
	sc1(SYS_close, fd);
	return n;
}

void _start(void)
{
	s64 total, n1, n2;
	int i, s0, cnt = 0, first, T;
	int r1, r2;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc5(SYS_mount, (s64)"devtmpfs", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);

	emit_str("\n@@@ THOR P49 @@@\n");

	slp(8);
	n1 = read_sector0();
	r1 = (n1 >= 512) ? 1 : 0;
	emit_str("early read=");
	emit_num(n1);

	slp(27);
	n2 = read_sector0();
	r2 = (n2 >= 512) ? 1 : 0;
	emit_str(" late read=");
	emit_num(n2);

	if (!r1 && !r2)
		T = 40;
	else if (r1 && !r2)
		T = 100;
	else if (r1 && r2)
		T = 220;
	else
		T = 280;

	emit_str(" -> T=");
	emit_num(T);
	emit_str("\n");

	total = sc4(SYS_syslog, SYSLOG_ACTION_READ_ALL, (s64)klog, KLOG_MAX - 1, 0);
	if (total < 0)
		total = 0;
	klog[(int)total] = 0;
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
	emit_str("@@@ end P49 @@@\n");

	{
		int rest = T - 35;

		if (rest > 0)
			slp(rest);
	}
	n1 = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", 1, 0);
	if (n1 >= 0)
		sc3(SYS_write, n1, (s64)"c", 1);

	for (;;)
		slp(3600);
}