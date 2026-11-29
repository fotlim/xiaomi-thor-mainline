/*
 * 探针50：只读验证「能不能从 /dev/sda 直接按 GPT 找到 misc 分区」
 * （这一步全是读操作，安全。以后写日志就靠拿到的 LBA 偏移，绕开挂死的分区节点）
 *
 * 编码：
 *   T=40   读不到 GPT 头 / 签名不对
 *   T=100  GPT 正常但没找到名字为 misc 的分区
 *   T=220  找到 misc 分区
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
#define SHOW     22

static char klog[KLOG_MAX];
static int moff[MOFF_MAX];
static unsigned char sec[512];

static const char *KW_LOG[] = {
	"1d84000", "ufshc", "scsi", "sd 0", "sda", "block", "deferred",
	"failed", "error", "gpt", "partition",
};
#define N_KW_LOG (int)(sizeof(KW_LOG) / sizeof(KW_LOG[0]))

static void slp(long sec_)
{
	static long ts[2];

	ts[0] = sec_;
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

static u64 le64(const unsigned char *p)
{
	u64 v = 0;
	int i;

	for (i = 7; i >= 0; i--)
		v = (v << 8) | p[i];
	return v;
}

static u32 le32(const unsigned char *p)
{
	return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24);
}

/* 读 LBA 处的 512 字节，返回实际读到的字节数 */
static s64 read_lba(s64 fd, u64 lba, unsigned char *buf)
{
	if (sc3(SYS_lseek, fd, (s64)(lba * 512ULL), SEEK_SET) < 0)
		return -1;
	return sc3(SYS_read, fd, (s64)buf, 512);
}

void _start(void)
{
	s64 fd, total, n;
	int i, s0, cnt = 0, first, T;
	int found = 0;
	u64 ent_lba = 0, misc_lba = 0, misc_sz = 0;
	u32 nent = 0, esz = 0;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc5(SYS_mount, (s64)"devtmpfs", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);

	emit_str("\n@@@ THOR P50: GPT locate misc @@@\n");
	slp(10);

	fd = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDONLY, 0);
	emit_str("open sda=");
	emit_num(fd);
	emit_str("\n");

	if (fd >= 0) {
		n = read_lba(fd, 1, sec);
		emit_str("read lba1=");
		emit_num(n);
		if (n == 512 && sec[0] == 'E' && sec[1] == 'F' && sec[2] == 'I' &&
		    sec[3] == ' ' && sec[4] == 'P' && sec[5] == 'A' && sec[6] == 'R' &&
		    sec[7] == 'T') {
			ent_lba = le64(&sec[72]);
			nent = le32(&sec[80]);
			esz = le32(&sec[84]);
			emit_str(" gpt ok nent=");
			emit_num(nent);
			emit_str(" esz=");
			emit_num(esz);

			/* 逐扇区扫描分区表，找名字 "misc"（UTF-16LE） */
			{
				u64 e;
				u32 idx;

				for (idx = 0; idx < nent && idx < 160; idx++) {
					u64 off = (u64)idx * esz;
					u64 lba = ent_lba + off / 512;
					u32 in_sec = (u32)(off % 512);
					const unsigned char *e2;

					if (in_sec + esz > 512)
						break;	/* 简单起见只处理不跨扇区的情况 */
					if (read_lba(fd, lba, sec) != 512)
						break;
					e2 = &sec[in_sec];
					/* 名字 'misc' */
					if (e2[56] == 'm' && e2[57] == 0 &&
					    e2[58] == 'i' && e2[59] == 0 &&
					    e2[60] == 's' && e2[61] == 0 &&
					    e2[62] == 'c' && e2[63] == 0) {
						found = 1;
						e = le64(&e2[32]);
						misc_lba = e;
						misc_sz = le64(&e2[40]) - e + 1;
						emit_str(" MISC idx=");
						emit_num(idx);
						emit_str(" lba=");
						emit_num((s64)e);
						emit_str(" secs=");
						emit_num((s64)misc_sz);
						break;
					}
				}
			}
		} else {
			emit_str(" no gpt");
		}
		sc1(SYS_close, fd);
	}

	if (fd < 0 || nent == 0)
		T = 40;
	else if (!found)
		T = 100;
	else
		T = 220;

	emit_str("\n -> T=");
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
	emit_str("@@@ end P50 @@@\n");

	{
		int rest = T - 10;

		if (rest > 0)
			slp(rest);
	}
	n = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", 1, 0);
	if (n >= 0)
		sc3(SYS_write, n, (s64)"c", 1);

	for (;;)
		slp(3600);
}