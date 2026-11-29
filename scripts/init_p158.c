/*
 * probe158: 读 PMIC ADC 的 IIO 通道值，确认新加的 19 个通道真的能用。
 *   - 列 /sys/bus/iio/devices/iio:device0/
 *   - 把里面所有 *_raw 文件读出来（前 24 个），名字+值一起写到 trace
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

#define MTD_BASE   33554432L
#define SLOT_SIZE  2097152L
#define NSLOT      8
#define T_OFF      131072L

static char rep[4096];
static long rl;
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

static void catfile(const char *tag, const char *path)
{
	char b[64];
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
	n = sc3(SYS_read, fd, (s64)b, 40);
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
		apnl();
		flush();
		return;
	}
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
	apnl();
	flush();
}

void _start(void)
{
	char base[] = "/sys/bus/iio/devices/iio:device0/";
	char path[100];
	s64 fd;
	int i;

	rl = 0;
	sc3(SYS_mkdirat, AT_FDCWD, (s64)"/dev", 0755);
	sc3(SYS_mkdirat, AT_FDCWD, (s64)"/proc", 0755);
	sc3(SYS_mkdirat, AT_FDCWD, (s64)"/sys", 0755);
	sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	ap("# p158 iio values\n");
	flush();
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);
	sc5(SYS_mount, (s64)"sysfs", (s64)"/sys", (s64)"sysfs", 0, 0);

	slp_ms(8000);

	listdir("iio", "/sys/bus/iio/devices");
	catfile("name", "/sys/bus/iio/devices/iio:device0/name");

	/* 逐个读几个关键通道的 raw + scale */
	{
		const char *ch[12];
		int c;

		ch[0] = "in_temp0_raw";
		ch[1] = "in_temp0_scale";
		ch[2] = "in_voltage0_raw";
		ch[3] = "in_voltage0_scale";
		ch[4] = "in_voltage7_raw";
		ch[5] = "in_voltage7_scale";
		ch[6] = "in_voltage8_raw";
		ch[7] = "in_voltage8_scale";
		ch[8] = "in_temp1_raw";
		ch[9] = "in_temp1_scale";
		ch[10] = "in_voltage9_raw";
		ch[11] = "in_voltage9_scale";

		for (c = 0; c < 12; c++) {
			int k = 0;

			while (base[k]) {
				path[k] = base[k];
				k++;
			}
			{
				int m = 0;

				while (ch[c][m]) {
					path[k++] = ch[c][m++];
				}
			}
			path[k] = 0;
			catfile(ch[c], path);
		}
	}

	/* 也读一下 battery 相关（如果有 power_supply） */
	listdir("ps", "/sys/class/power_supply");
	catfile("vbat", "/sys/class/power_supply/battery/voltage_now");

	ap("DONE\n");
	flush();
	fd = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);
	if (fd >= 0)
		sc3(SYS_write, fd, (s64)"b", 1);
	for (;;)
		slp_ms(1000);
}