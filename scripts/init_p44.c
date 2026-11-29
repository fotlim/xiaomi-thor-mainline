/*
 * 探针44：UFS 起来之后的「富信息版」摘要
 *   ① /dev/sda 能不能打开、容量多大（读 /sys/block/sda/size）
 *   ② devices_deferred 还剩什么
 *   ③ 过滤后的 dmesg 尾部（ufs/scsi/block/deferred/failed）
 * 然后停机，看门狗 30 分钟，方便拍照。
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
#define FILE_MAX  (64 * 1024)
#define MOFF_MAX  1024
#define SHOW      28

static char klog[KLOG_MAX];
static char fbuf[FILE_MAX];
static int moff[MOFF_MAX];

static const char *KW_LOG[] = {
	"1d84000", "1d80000", "ufshc", "ufs_qcom", "ufshcd", "scsi",
	"sd 0:", "sda", "block", "deferred", "failed", "error",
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

static s64 rd(const char *path, char *buf, int max)
{
	s64 fd, n;

	fd = sc4(SYS_openat, -100, (s64)path, O_RDONLY, 0);
	if (fd < 0)
		return fd;
	n = sc3(SYS_read, fd, (s64)buf, (s64)max);
	sc1(SYS_close, fd);
	return n;
}

void _start(void)
{
	s64 n, fd;
	int i, s0, cnt = 0, first;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc5(SYS_mount, (s64)"devtmpfs", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc2(SYS_mkdir, (s64)"/sys", 0755);
	sc5(SYS_mount, (s64)"sysfs", (s64)"/sys", (s64)"sysfs", 0, 0);
	sc2(SYS_mkdir, (s64)"/dbg", 0755);
	sc5(SYS_mount, (s64)"none", (s64)"/dbg", (s64)"debugfs", 0, 0);

	slp(35);

	emit_str("\n@@@ THOR P44: UFS status @@@\n");

	fd = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDONLY, 0);
	emit_str("/dev/sda open ret=");
	emit_num(fd);
	emit_str("\n");
	if (fd >= 0)
		sc1(SYS_close, fd);

	n = rd("/sys/block/sda/size", fbuf, 63);
	emit_str("/sys/block/sda/size ret=");
	emit_num(n);
	if (n > 0) {
		fbuf[n] = 0;
		emit_str(" val=");
		for (i = 0; i < (int)n && fbuf[i] != '\n'; i++)
			emit(&fbuf[i], 1);
	}
	emit_str("\n");

	n = rd("/sys/class/block/sda/dev", fbuf, 63);
	emit_str("/sys/class/block/sda/dev ret=");
	emit_num(n);
	if (n > 0) {
		fbuf[n] = 0;
		emit_str(" val=");
		for (i = 0; i < (int)n && fbuf[i] != '\n'; i++)
			emit(&fbuf[i], 1);
	}
	emit_str("\n");

	emit_str("--- deferred ---\n");
	n = rd("/dbg/devices_deferred", fbuf, FILE_MAX - 1);
	if (n <= 0) {
		emit_str("(none, ret=");
		emit_num(n);
		emit_str(")\n");
	} else {
		fbuf[n] = 0;
		emit(fbuf, (int)n);
	}

	/* dmesg 尾部 */
	n = sc4(SYS_syslog, SYSLOG_ACTION_READ_ALL, (s64)klog, KLOG_MAX - 1, 0);
	if (n < 0)
		n = 0;
	klog[(int)n] = 0;
	s0 = 0;
	for (i = 0; i < (int)n; i++) {
		if (klog[i] != '\n')
			continue;
		if (has_kw(&klog[s0], i - s0)) {
			moff[cnt % MOFF_MAX] = s0;
			cnt++;
		}
		s0 = i + 1;
	}
	emit_str("--- dmesg (");
	emit_num(cnt);
	emit_str(" hits, tail ") ;
	emit_num(cnt > SHOW ? SHOW : cnt);
	emit_str(") ---\n");
	first = cnt - SHOW;
	if (first < 0)
		first = 0;
	for (i = first; i < cnt; i++) {
		int k = moff[i % MOFF_MAX];
		int e = k;

		while (e < (int)n && klog[e] != '\n')
			e++;
		if (e < (int)n)
			e++;
		emit(&klog[k], e - k);
	}
	emit_str("@@@ end P44 @@@\n");

	for (;;)
		slp(3600);
}