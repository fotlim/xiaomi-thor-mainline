/*
 * 探针51：把过滤后的内核日志写进 mtdoops 分区（sdX15，起始 LBA 65536，大小 16MB）
 *        写在它内部 +8MB 的位置，远离厂商放在开头的 pstore 头。
 *
 * 记录格式（与 scripts/E5_read_log.ps1 对齐）：
 *   char magic[8] = "THORLOG1"
 *   u32  version = 1
 *   u32  log_len
 *   u32  ndev = 0
 *   u32  flags = 0
 *   log_len 字节文本
 *
 * 注意：直接对 /dev/sda 按字节偏移写，绕开「open 分区节点会挂住」的问题。
 * 编码：T=40 打不开 /dev/sda；T=100 写失败/写短；T=220 写成功。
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
#define SYS_write     64
#define SYS_fsync     82
#define SYS_nanosleep 101
#define SYS_syslog    116

#define O_RDONLY 0
#define O_RDWR   2
#define O_SYNC   0x101000
#define SEEK_SET 0
#define SYSLOG_ACTION_READ_ALL 3

/* mtdoops: LBA 65536 -> 字节 0x2000000；写入点取它内部 +8MB */
#define MTDOOPS_BASE  (65536ULL * 512ULL)
#define LOG_OFF       (MTDOOPS_BASE + 8388608ULL)

#define KLOG_MAX (160 * 1024)
#define OUT_MAX  (512 * 1024)

static char klog[KLOG_MAX];
static char out[OUT_MAX];

static const char *KW_LOG[] = {
	"thor", "ufs", "1d84000", "1d80000", "scsi", "sda", "block",
	"deferred", "failed", "error", "rpmh", "regulat", "ldo", "8350",
	"gcc", "clk", "rcg", "panic", "oops", "SError", "dwc3", "usb",
	"serial", "i2c", "tlmm", "pinctrl", "ramoops", "pstore",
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

static void put_le32(char *p, u32 v)
{
	p[0] = (char)(v & 0xff);
	p[1] = (char)((v >> 8) & 0xff);
	p[2] = (char)((v >> 16) & 0xff);
	p[3] = (char)((v >> 24) & 0xff);
}

void _start(void)
{
	s64 fd, total, n;
	int i, s0, cnt = 0, off = 0, lines = 0;
	int T;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc5(SYS_mount, (s64)"devtmpfs", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);

	slp(20);

	emit_str("\n@@@ THOR P51: write log to mtdoops @@@\n");

	total = sc4(SYS_syslog, SYSLOG_ACTION_READ_ALL, (s64)klog, KLOG_MAX - 1, 0);
	if (total < 0)
		total = 0;
	klog[(int)total] = 0;

	/* 组包 */
	{
		const char *m = "THORLOG1";

		for (i = 0; i < 8; i++)
			out[i] = m[i];
	}
	put_le32(&out[8], 1);		/* version */
	off = 24;

	s0 = 0;
	for (i = 0; i < (int)total; i++) {
		if (klog[i] != '\n')
			continue;
		if (has_kw(&klog[s0], i - s0)) {
			int len = i - s0 + 1;

			if (off + len >= OUT_MAX - 8)
				break;
			{
				int q;

				for (q = 0; q < len; q++)
					out[off + q] = klog[s0 + q];
			}
			off += len;
			lines++;
		}
		s0 = i + 1;
	}
	put_le32(&out[12], (u32)(off - 24));	/* log_len */
	put_le32(&out[16], 0);			/* ndev */
	put_le32(&out[20], 0);			/* flags */

	emit_str("lines=");
	emit_num(lines);
	emit_str(" bytes=");
	emit_num(off);
	emit_str(" off=");
	emit_num((s64)LOG_OFF);

	fd = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDWR | O_SYNC, 0);
	emit_str("\nopen sda rw=");
	emit_num(fd);

	n = -1;
	if (fd >= 0) {
		if (sc3(SYS_lseek, fd, (s64)LOG_OFF, SEEK_SET) >= 0)
			n = sc3(SYS_write, fd, (s64)out, (s64)off);
		sc1(SYS_fsync, fd);
		sc1(SYS_close, fd);
	}
	emit_str(" written=");
	emit_num(n);
	emit_str("\n");

	if (fd < 0)
		T = 40;
	else if (n != off)
		T = 100;
	else
		T = 220;

	emit_str("@@@ end P51 @@\n");

	{
		int rest = T - 20;

		if (rest > 0)
			slp(rest);
	}
	n = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", 1, 0);
	if (n >= 0)
		sc3(SYS_write, n, (s64)"c", 1);

	for (;;)
		slp(3600);
}