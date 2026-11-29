/*
 * 探针14：把「关键日志 + deferred 设备名单」直接刷到控制台上，然后停住。
 *
 * 为什么这么做：
 *   - 已经验证 simpledrm 绑定后控制台不灭，字可以留很久；
 *   - 但整篇日志几千行，一屏只能看到尾部 160 行左右；
 *   - 所以在这里先按关键词过滤（defer / fail / error / rsc / rpmh / ufs / phy ...），
 *     再把 /sys/kernel/debug/devices_deferred 的名单打在最后 —— 正好一屏看完。
 *
 * 依赖：init 作为 initramfs 的 /init 运行时，内核已经把 /dev/console 打开在 fd 0/1/2 上，
 *       所以直接 write(1, ...) 就是写屏幕，不需要挂任何文件系统（debugfs 除外）。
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
#define DEF_MAX   8192
#define OUT_CHUNK 2048

static char klog[KLOG_MAX];
static char defbuf[DEF_MAX];
static char outbuf[OUT_CHUNK];

/* 只列小写关键词，比较时把行内字符转小写 */
static const char *KW[] = {
	"defer", "fail", "error", "unable", "invalid", "not ready",
	"rsc", "rpmh", "gcc", "ufshc", "ufs_", "phy", "dwc3",
	"genpd", "iommu", "interconnect", "timeout", "timed out",
	"denied", "refuse", "no such", "not found", "missed",
};
#define N_KW (int)(sizeof(KW) / sizeof(KW[0]))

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

	for (k = 0; k < N_KW; k++) {
		const char *w = KW[k];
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

/* 把一段字符写进控制台 */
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

static int strlen_(const char *s)
{
	int n = 0;

	while (s[n])
		n++;
	return n;
}

void _start(void)
{
	s64 n, fd;
	int total, i, start, len, printed = 0, scanned = 0;
	char *p;

	emit_str("\n===== THOR PROBE14: filtered kernel log =====\n");

	/* ① 取整篇内核日志 */
	total = (int)sc4(SYS_syslog, SYSLOG_ACTION_READ_ALL, (s64)klog, KLOG_MAX, 0);
	if (total < 0)
		total = 0;

	/* ② 逐行过滤 */
	start = 0;
	for (i = 0; i < total; i++) {
		if (klog[i] != '\n')
			continue;
		len = i - start;
		scanned++;
		if (len > 2 && has_kw(&klog[start], len)) {
			emit(&klog[start], len + 1);
			printed++;
		}
		start = i + 1;
	}

	emit_str("===== END filtered (");
	/* 把两个数字格式化成十进制 */
	{
		char num[12];
		int v = printed, k = 0, t;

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
	emit_str(" of ");
	{
		char num[12];
		int v = scanned, k = 0, t;

		while (v) {
			num[k++] = (char)('0' + v % 10);
			v /= 10;
		}
		for (t = 0; t < k / 2; t++) {
			char c = num[t];

			num[t] = num[k - 1 - t];
			num[k - 1 - t] = c;
		}
		emit(num, k);
	}
	emit_str(" lines) =====\n");

	/* ③ deferred 设备名单（放最后，保证在一屏里）*/
	emit_str("===== devices_deferred =====\n");
	sc2(SYS_mkdir, (s64)"/dbg", 0755);
	sc5(SYS_mount, (s64)"none", (s64)"/dbg", (s64)"debugfs", 0, 0);
	fd = sc4(SYS_openat, -100, (s64)"/dbg/devices_deferred", O_RDONLY, 0);
	if (fd < 0) {
		emit_str("(open /dbg/devices_deferred failed)\n");
	} else {
		n = sc3(SYS_read, fd, (s64)defbuf, DEF_MAX - 1);
		sc1(SYS_close, fd);
		if (n <= 0) {
			emit_str("(empty)\n");
		} else {
			defbuf[n] = 0;
			emit(defbuf, (int)n);
		}
	}

	emit_str("===== end. halting =====\n");

	/* ④ 停住，慢慢拍照 */
	for (;;)
		slp(3600);
}