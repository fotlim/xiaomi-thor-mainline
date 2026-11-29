/*
 * probe125: 把 /sys 里的实况写成文本报告，落盘到 UFS，再从 Android 读回来
 *
 * —— 这样就不用再猜路径名了：直接看内核自己列出了什么。
 *
 * 报告写到两个位置（跨两个 mtdoops slot，Android 下次启动最多擦掉一个）：
 *   47.0 MiB  (sda 内偏移 49283072)
 *   43.5 MiB  (45613056)
 * 每个位置写 16 KiB（4096 字节 × 4）。
 *
 * Android 侧读回（root）：
 *   dd if=/dev/block/sda bs=4096 skip=12032 count=4 2>/dev/null | strings
 *   dd if=/dev/block/sda bs=4096 skip=11136 count=4 2>/dev/null | strings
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

#define SYS_mkdir      34
#define SYS_mount      40
#define SYS_openat     56
#define SYS_close      57
#define SYS_lseek      62
#define SYS_read       63
#define SYS_write      64
#define SYS_fsync      82
#define SYS_getdents64 61
#define SYS_nanosleep  101

#define O_RDONLY    0
#define O_WRONLY    1
#define O_RDWR      2
#define O_DIRECTORY 0x10000
#define SEEK_SET    0

#define OFF_A 49283072L
#define OFF_B 45613056L
#define RLEN  16384

static char rep[RLEN];
static long rl = 0;
static long ts[2];

static void slp(long sec)
{
	ts[0] = sec;
	ts[1] = 0;
	sc2(SYS_nanosleep, (s64)ts, 0);
}

static void ap(const char *s)
{
	while (*s && rl < RLEN - 1)
		rep[rl++] = *s++;
}

static void apn(s64 v)
{
	char b[24];
	int i = 0, j;

	if (v < 0) {
		ap("-");
		v = -v;
	}
	do {
		b[i++] = '0' + (v % 10);
		v /= 10;
	} while (v && i < 20);
	for (j = i - 1; j >= 0; j--)
		if (rl < RLEN - 1)
			rep[rl++] = b[j];
}

static int has(const char *s, const char *sub)
{
	int i, j;

	for (i = 0; s[i]; i++) {
		for (j = 0; sub[j] && s[i + j] == sub[j]; j++)
			;
		if (!sub[j])
			return 1;
	}
	return 0;
}

/* 列目录，只列名字里含 sub 的（sub=NULL 全列） */
static void list(const char *path, const char *sub, int max)
{
	static char db[4096];
	s64 fd, n;
	int cnt = 0;

	ap("\n== ");
	ap(path);
	ap(" ==");
	if (sub) {
		ap("  [*");
		ap(sub);
		ap("*]");
	}
	ap("\n");

	fd = sc4(SYS_openat, -100, (s64)path, O_RDONLY | O_DIRECTORY, 0);
	if (fd < 0) {
		ap("(can not open)\n");
		return;
	}
	for (;;) {
		long off = 0;

		n = sc3(SYS_getdents64, fd, (s64)db, 4096);
		if (n <= 0)
			break;
		while (off < n) {
			unsigned short reclen = *(unsigned short *)(db + off + 16);
			char *nm = db + off + 19;

			if (nm[0] != '.' && (!sub || has(nm, sub)) && cnt < max) {
				ap(nm);
				ap("\n");
				cnt++;
			}
			off += reclen;
		}
	}
	sc1(SYS_close, fd);
	if (!cnt)
		ap("(empty)\n");
}

static void cat(const char *path, int max)
{
	static char b[512];
	s64 fd, n;

	fd = sc4(SYS_openat, -100, (s64)path, O_RDONLY, 0);
	if (fd < 0) {
		ap("(no ");
		ap(path);
		ap(")\n");
		return;
	}
	n = sc3(SYS_read, fd, (s64)b, max - 1);
	sc1(SYS_close, fd);
	if (n > 0) {
		int i;

		for (i = 0; i < n; i++)
			rep[rl++] = b[i];
		rep[rl++] = '\n';
	}
}

static int put(s64 off)
{
	s64 fd, n;
	long len = (rl + 4095) & ~4095L;

	fd = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDWR, 0);
	if (fd < 0)
		return -1;
	if (sc3(SYS_lseek, fd, off, SEEK_SET) < 0) {
		sc1(SYS_close, fd);
		return -1;
	}
	n = sc3(SYS_write, fd, (s64)rep, len);
	if (n != len) {
		sc1(SYS_close, fd);
		return -1;
	}
	sc1(SYS_fsync, fd);
	sc1(SYS_close, fd);
	return 0;
}

void _start(void)
{
	int i;

	for (i = 0; i < RLEN; i++)
		rep[i] = 0;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc2(SYS_mkdir, (s64)"/sys", 0755);
	sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);
	sc5(SYS_mount, (s64)"sysfs", (s64)"/sys", (s64)"sysfs", 0, 0);

	/* 等设备探测完（UFS 也要等） */
	slp(12);

	ap("# THOR report  uptime=");
	cat("/proc/uptime", 64);
	ap("\n");

	list("/sys/bus/platform/devices", "usb", 20);
	list("/sys/bus/platform/devices", "88e3", 10);
	list("/sys/bus/platform/devices", "88e8", 10);
	list("/sys/bus/platform/drivers/dwc3", 0, 10);
	list("/sys/bus/platform/drivers/dwc3-qcom", 0, 10);
	list("/sys/class/udc", 0, 10);
	list("/sys/class/tty", "GS", 10);
	list("/sys/bus/i2c/devices", "004f", 10);
	list("/sys/bus/i2c/devices", "5-", 10);
	list("/sys/class/extcon", 0, 10);
	list("/sys/class/typec", 0, 10);

	ap("\n-- dri/state --\n");
	cat("/sys/class/udc/1c00000.usb/state", 64);
	cat("/sys/class/udc/a600000.usb/state", 64);

	ap("\n-- /dev --\n");
	list("/dev", 0, 40);

	put(OFF_A);
	put(OFF_B);

	{
		s64 fd = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);

		if (fd >= 0)
			sc3(SYS_write, fd, (s64)"b", 1);
	}
	for (;;)
		slp(3600);
}