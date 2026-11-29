/*
 * probe159: 先列 /sys/bus/iio/devices/iio:device0/ 的真实文件名，
 *           再逐个读里面所有 *_raw / *_input / *_scale 的值。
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

static char rep[8192];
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
	while (*s && rl < 7900)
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
		if (rl < 7990)
			rep[rl++] = b[j];
}

static void apnl(void)
{
	if (rl < 7990)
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
		sc3(SYS_write, fd, (s64)rep, 8192);
	}
	sc1(SYS_fsync, fd);
	sc1(SYS_close, fd);
}

static void readval(const char *path)
{
	char b[40];
	s64 fd, n;
	int i;

	fd = sc4(SYS_openat, -100, (s64)path, O_RDONLY, 0);
	if (fd < 0) {
		ap("(err)");
		return;
	}
	n = sc3(SYS_read, fd, (s64)b, 36);
	sc1(SYS_close, fd);
	if (n > 0) {
		for (i = 0; i < n; i++) {
			char c = b[i];

			if (c == '\n')
				c = ' ';
			if (rl < 7900)
				rep[rl++] = c;
		}
	}
}

void _start(void)
{
	static char db[4096];
	char path[160];
	const char *base = "/sys/bus/iio/devices/iio:device0/";
	s64 fd, n;
	int i;

	rl = 0;
	sc3(SYS_mkdirat, AT_FDCWD, (s64)"/dev", 0755);
	sc3(SYS_mkdirat, AT_FDCWD, (s64)"/proc", 0755);
	sc3(SYS_mkdirat, AT_FDCWD, (s64)"/sys", 0755);
	sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	ap("# p159 iio dump\n");
	flush();
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);
	sc5(SYS_mount, (s64)"sysfs", (s64)"/sys", (s64)"sysfs", 0, 0);

	slp_ms(8000);

	fd = sc4(SYS_openat, -100, (s64)base, O_RDONLY, 0);
	ap("open=");
	apn(fd);
	apnl();
	if (fd < 0)
		goto out;

	/* 把目录项收集成名字列表，再逐个读值 */
	{
		int guard = 0;

		while (guard++ < 4) {
			long off = 0;

			n = sc3(SYS_getdents64, fd, (s64)db, 4096);
			if (n <= 0)
				break;
			while (off < n) {
				unsigned short reclen = *(unsigned short *)(db + off + 16);
				char *nm = db + off + 19;
				int k = 0, m = 0;
				int want = 0;

				if (reclen == 0)
					break;
				off += reclen;
				if (nm[0] == '.')
					continue;
				/* 只挑 *_raw / *_input */
				{
					int l = 0;

					while (nm[l])
						l++;
					if (l > 4 &&
					    ((nm[l - 4] == '_' && nm[l - 3] == 'r' && nm[l - 2] == 'a' && nm[l - 1] == 'w') ||
					     (nm[l - 6] == '_' && nm[l - 5] == 'i' && nm[l - 4] == 'n' && nm[l - 3] == 'p' &&
					      nm[l - 2] == 'u' && nm[l - 1] == 't')))
						want = 1;
				}
				if (!want)
					continue;
				while (base[k]) {
					path[k] = base[k];
					k++;
				}
				while (nm[m]) {
					path[k++] = nm[m++];
				}
				path[k] = 0;
				ap(nm);
				ap("=");
				readval(path);
				apnl();
			}
		}
	}
	sc1(SYS_close, fd);

	/* 再列一遍全部名字，确认有哪些通道 */
	ap("--- names ---\n");
	fd = sc4(SYS_openat, -100, (s64)base, O_RDONLY, 0);
	if (fd >= 0) {
		int guard = 0;

		while (guard++ < 4) {
			long off = 0;

			n = sc3(SYS_getdents64, fd, (s64)db, 4096);
			if (n <= 0)
				break;
			while (off < n) {
				unsigned short reclen = *(unsigned short *)(db + off + 16);
				char *nm = db + off + 19;

				if (reclen == 0)
					break;
				off += reclen;
				if (nm[0] == '.')
					continue;
				{
					int l = 0;

					while (nm[l] && l < 30)
						l++;
					if (l <= 2) {	/* 只留短名（label） */
						ap(nm);
						apnl();
					}
				}
			}
		}
		sc1(SYS_close, fd);
	}

out:
	ap("DONE\n");
	flush();
	fd = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);
	if (fd >= 0)
		sc3(SYS_write, fd, (s64)"b", 1);
	for (;;)
		slp_ms(1000);
}