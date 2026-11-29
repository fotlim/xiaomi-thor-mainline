/*
 * probe135: 两件事一次问清（8-slot 文本通道，能活过一次 Android 启动）
 *   A) 目录到底能不能打开：同一路径用 0 / 0x10000 两种 flags 各开一次
 *   B) /sys/class/udc 里有没有东西（getdents 条数、字节数）
 *
 * trace 行含义： E<n> tag ret=<v>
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
#define SYS_faccessat  48
#define SYS_openat     56
#define SYS_close      57
#define SYS_getdents64 61
#define SYS_lseek      62
#define SYS_write      64
#define SYS_fsync      82
#define SYS_nanosleep  101

#define O_RDONLY    0
#define O_DIRECTORY 0x10000

#define MTD_BASE   33554432L
#define SLOT_SIZE  2097152L
#define NSLOT      8
#define IN_SLOT    131072L
#define REP_LEN    4096

static char rep[REP_LEN];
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
	while (*s && rl < REP_LEN - 8)
		rep[rl++] = *s++;
}

static void apln(s64 v)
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
		if (rl < REP_LEN - 8)
			rep[rl++] = b[j];
}

static void apnl(void)
{
	if (rl < REP_LEN - 8)
		rep[rl++] = '\n';
}

static void flush(void)
{
	s64 fd;
	int i;

	fd = sc4(SYS_openat, -100, (s64)"/dev/sda", 2, 0);
	if (fd < 0) {
		ap("!! no /dev/sda\n");
		return;
	}
	for (i = 0; i < NSLOT; i++) {
		s64 off = MTD_BASE + (s64)i * SLOT_SIZE + IN_SLOT;

		if (sc3(SYS_lseek, fd, off, 0) < 0)
			continue;
		sc3(SYS_write, fd, (s64)rep, REP_LEN);
	}
	sc1(SYS_fsync, fd);
	sc1(SYS_close, fd);
}

static void step(const char *tag, s64 v)
{
	ap(tag);
	ap(" ret=");
	apln(v);
	apnl();
	flush();
}

/* 打开目录并把 getdents 的字节数/条数记下来 */
static void dirprobe(const char *tag, const char *path, long flags)
{
	static char db[2048];
	s64 fd, n;
	int cnt = 0;

	ap(tag);
	ap(" flags=");
	apln(flags);
	ap(" open=");
	fd = sc4(SYS_openat, -100, (s64)path, flags, 0);
	apln(fd);
	if (fd >= 0) {
		n = sc3(SYS_getdents64, fd, (s64)db, 2048);
		ap(" gd=");
		apln(n);
		if (n > 0) {
			long off = 0;
			int guard = 0;

			while (off < n && guard++ < 128) {
				unsigned short reclen = *(unsigned short *)(db + off + 16);
				char *nm = db + off + 19;

				if (reclen == 0)
					break;
				if (nm[0] != '.')
					cnt++;
				off += reclen;
			}
		}
		ap(" cnt=");
		apln(cnt);
		sc1(SYS_close, fd);
	}
	apnl();
	flush();
}

void _start(void)
{
	rl = 0;
	ap("# p135 dir/udc probe\n");
	flush();

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc2(SYS_mkdir, (s64)"/sys", 0755);
	step("E0 mount dev", sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0));
	step("E1 mount proc", sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0));
	step("E2 mount sysfs", sc5(SYS_mount, (s64)"sysfs", (s64)"/sys", (s64)"sysfs", 0, 0));

	slp_ms(8000);

	dirprobe("E3", "/sys/class/udc", 0);
	dirprobe("E4", "/sys/class/udc", O_DIRECTORY);
	step("E5 faccess udc", sc4(SYS_faccessat, -100, (s64)"/sys/class/udc", 0, 0));
	dirprobe("E6", "/dev", 0);
	dirprobe("E7", "/dev", O_DIRECTORY);
	dirprobe("E8", "/sys/class/udc", 0x800 /* O_NONBLOCK */);

	step("DONE", 0);
	{
		s64 b = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", 1, 0);

		if (b >= 0)
			sc3(SYS_write, b, (s64)"b", 1);
	}
	for (;;)
		slp_ms(1000);
}