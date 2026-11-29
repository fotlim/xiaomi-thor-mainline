/*
 * probe155: 热/ADC 现状摸底（文本报告 + 完整日志）
 *   - 列 /sys/class/thermal（zone 名字）
 *   - 读 thermal_zone0..11 的 type/temp
 *   - 列 /sys/class/hwmon、/sys/bus/iio/devices
 *   - 抓 /dev/kmsg 全文（找 tsens / thermal / adc 相关）
 *
 * trace 在 slot +128 KiB；日志在 +700 KiB（512 KiB）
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

#define SYS_mkdirat    34
#define SYS_mount      40
#define SYS_openat     56
#define SYS_close      57
#define SYS_getdents64 61
#define SYS_lseek      62
#define SYS_read       63
#define SYS_write      64
#define SYS_fsync      82
#define SYS_nanosleep  101

#define AT_FDCWD (-100)
#define O_RDONLY 0
#define O_WRONLY 1
#define O_RDWR   2
#define O_NONBLOCK 0x800

#define MTD_BASE   33554432L
#define SLOT_SIZE  2097152L
#define NSLOT      8
#define T_OFF      131072L
#define L_OFF      716800L
#define LOGSZ      (512 * 1024)

static char rep[4096];
static long rl;
static char logb[LOGSZ];
static long ts[2];

static void slp_ms(long ms)
{
	ts[0] = ms / 1000;
	ts[1] = (ms % 1000) * 1000000L;
	sc2(SYS_nanosleep, (s64)ts, 0);
}

static void ap(const char *s)
{
	while (*s && rl < 3900)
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
		if (rl < 3990)
			rep[rl++] = b[j];
}

static void apnl(void)
{
	if (rl < 3990)
		rep[rl++] = '\n';
}

static void flush(void)
{
	s64 fd;
	int i;

	fd = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDWR, 0);
	if (fd < 0) {
		ap("!! no /dev/sda\n");
		return;
	}
	for (i = 0; i < NSLOT; i++) {
		s64 off = MTD_BASE + (s64)i * SLOT_SIZE + T_OFF;

		if (sc3(SYS_lseek, fd, off, 0) < 0)
			continue;
		sc3(SYS_write, fd, (s64)rep, 4096);
	}
	sc1(SYS_fsync, fd);
	sc1(SYS_close, fd);
}

static void listdir(const char *tag, const char *path)
{
	static char db[2048];
	s64 fd, n;

	ap(tag);
	ap(":");
	fd = sc4(SYS_openat, -100, (s64)path, O_RDONLY, 0);
	if (fd < 0) {
		ap("err");
		apn(fd);
	} else {
		n = sc3(SYS_getdents64, fd, (s64)db, 2048);
		sc1(SYS_close, fd);
		if (n > 0) {
			long off = 0;

			while (off < n) {
				unsigned short reclen = *(unsigned short *)(db + off + 16);
				char *nm = db + off + 19;

				if (reclen == 0)
					break;
				if (nm[0] != '.') {
					ap(nm);
					ap(" ");
				}
				off += reclen;
			}
		}
	}
	apnl();
	flush();
}

static void catfile(const char *tag, const char *path)
{
	char b[128];
	s64 fd, n;

	ap(tag);
	ap("=");
	fd = sc4(SYS_openat, -100, (s64)path, O_RDONLY, 0);
	if (fd < 0) {
		ap("err");
		apn(fd);
		apnl();
		return;
	}
	n = sc3(SYS_read, fd, (s64)b, 120);
	sc1(SYS_close, fd);
	if (n > 0) {
		int i;

		for (i = 0; i < n; i++) {
			char c = b[i];

			if (c == '\n')
				c = ' ';
			if (rl < 3900)
				rep[rl++] = c;
		}
	}
	apnl();
}

void _start(void)
{
	s64 fd, n, total = 0;
	int i, tries;

	rl = 0;
	sc3(SYS_mkdirat, AT_FDCWD, (s64)"/dev", 0755);
	sc3(SYS_mkdirat, AT_FDCWD, (s64)"/proc", 0755);
	sc3(SYS_mkdirat, AT_FDCWD, (s64)"/sys", 0755);
	sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	ap("# p155 thermal/adc\n");
	flush();
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);
	sc5(SYS_mount, (s64)"sysfs", (s64)"/sys", (s64)"sysfs", 0, 0);

	slp_ms(9000);

	listdir("thermal", "/sys/class/thermal");
	for (i = 0; i < 12; i++) {
		char p[80];
		int k = 0, m = 0;
		const char *base = "/sys/class/thermal/thermal_zone";
		char num[4];
		int d = 0;

		if (i >= 10) {
			num[d++] = '0' + (i / 10);
			num[d++] = '0' + (i % 10);
		} else {
			num[d++] = '0' + i;
		}
		num[d] = 0;
		while (base[k]) {
			p[k] = base[k];
			k++;
		}
		while (num[m])
			p[k++] = num[m++];
		p[k] = 0;
		{
			char q[100];
			int j = 0;

			while (p[j]) {
				q[j] = p[j];
				j++;
			}
			{
				const char *suf = "/type";
				int t = 0;

				while (suf[t])
					q[j++] = suf[t++];
			}
			q[j] = 0;
			catfile("z", q);
		}
		{
			char q[100];
			int j = 0;

			while (p[j]) {
				q[j] = p[j];
				j++;
			}
			{
				const char *suf = "/temp";
				int t = 0;

				while (suf[t])
					q[j++] = suf[t++];
			}
			q[j] = 0;
			catfile("t", q);
		}
	}

	listdir("hwmon", "/sys/class/hwmon");
	listdir("iio", "/sys/bus/iio/devices");
	listdir("i2cdev", "/sys/bus/i2c/devices");

	/* 日志 */
	fd = sc4(SYS_openat, -100, (s64)"/dev/kmsg", O_RDONLY | O_NONBLOCK, 0);
	if (fd >= 0) {
		for (tries = 0; tries < 64; tries++) {
			long room = LOGSZ - total;

			if (room > 16384)
				room = 16384;
			if (room <= 0)
				break;
			n = sc3(SYS_read, fd, (s64)(logb + total), room);
			if (n <= 0)
				break;
			total += n;
		}
		sc1(SYS_close, fd);
	}
	ap("log bytes=");
	apn(total);
	apnl();
	flush();

	{
		long len = (total + 4095) & ~4095L;
		s64 w = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDWR, 0);

		if (len < 4096)
			len = 4096;
		if (len > LOGSZ)
			len = LOGSZ;
		for (i = total; i < len; i++)
			logb[i] = 0;
		if (w >= 0) {
			for (i = 0; i < NSLOT; i++) {
				s64 off = MTD_BASE + (s64)i * SLOT_SIZE + L_OFF;

				if (sc3(SYS_lseek, w, off, 0) < 0)
					continue;
				sc3(SYS_write, w, (s64)logb, len);
			}
			sc1(SYS_fsync, w);
			sc1(SYS_close, w);
		}
	}

	ap("DONE\n");
	flush();
	{
		s64 b = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);

		if (b >= 0)
			sc3(SYS_write, b, (s64)"b", 1);
	}
	for (;;)
		slp_ms(1000);
}