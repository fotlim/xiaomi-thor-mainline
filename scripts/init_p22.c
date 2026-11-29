/*
 * 探针22：无需拍照的自上报版本
 *
 * 两个判决位：
 *   A = 1 表示日志里还有 "1d87000.phy: deferred"（UFS PHY 仍未启动）
 *   B = 1 表示 /dev/sda 能打开（UFS 出块设备了）
 *
 * 然后按 T = 30 + 20*A + 50*B 秒才调用 reboot()，
 * 这样只要在 Android 上读 /proc/uptime 反推复位时刻，就能算出 A 和 B：
 *   reset 延迟 ≈ 31 / 51 / 81 / 101 秒  分别对应 (A,B) = (0,0) (1,0) (0,1) (1,1)
 * 如果 reboot() 卡住，则由 loader 的看门狗在 WD 秒兜底（延迟 ≈ WD，也是可辨认的）。
 *
 * 屏幕上也照旧把关键日志尾部打出来，有人看的时候拍照即可。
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
#define SYS_reboot    142

#define O_RDONLY  0
#define SYSLOG_ACTION_READ_ALL 3

#define LINUX_REBOOT_MAGIC1 0xfee1dead
#define LINUX_REBOOT_MAGIC2 672274793
#define LINUX_REBOOT_CMD_RESTART 0x01234567

#define KLOG_MAX  (192 * 1024)
#define MOFF_MAX  4096
#define SHOW      40

static char klog[KLOG_MAX];
static int moff[MOFF_MAX];

static const char *KW_LOG[] = {
	"1d84000", "1d80000", "ufshc", "ufs_qcom", "ufshcd", "scsi",
	"sd 0:", "sda", "deferred", "phy", "probe with driver", "failed",
	"error", "block",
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

/* 整段里找子串 */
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
	int A = 0, B = 0, T;

	/* initramfs 里没有 /dev/mem，得自己挂 devtmpfs */
	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc5(SYS_mount, (s64)"devtmpfs", (s64)"/dev", (s64)"devtmpfs", 0, 0);

	slp(30);

	total = sc4(SYS_syslog, SYSLOG_ACTION_READ_ALL, (s64)klog, KLOG_MAX - 1, 0);
	if (total < 0)
		total = 0;
	klog[(int)total] = 0;

	A = find_str(klog, (int)total, "1d87000.phy: deferred") ? 1 : 0;
	B = (sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDONLY, 0) >= 0) ? 1 : 0;

	emit_str("\n@@@ THOR P22 @@@\n");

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

	/* 结果的明文（人看得懂，机器也能算） */
	emit_str("--- A(phy_deferred)=");
	emit_num(A);
	emit_str(" B(ufs_block)=");
	emit_num(B);
	emit_str(" ---\n");

	emit_str("--- BLOCK ---\n");
	{
		s64 f2;

		f2 = sc4(SYS_openat, -100, (s64)"/dev/sda11", 2, 0);
		emit_str("/dev/sda11 open ret=");
		emit_num(f2);
		emit_str("\n");
		f2 = sc4(SYS_openat, -100, (s64)"/dev/block/sda11", 0, 0);
		emit_str("/dev/block/sda11 open ret=");
		emit_num(f2);
		emit_str("\n");
	}
	emit_str("@@@ end P24 (halt, no reboot) @@@\n");

	/* 不重启，停在这里等看门狗（WD 秒）——留着画面给人拍 */
	for (;;)
		slp(3600);
}