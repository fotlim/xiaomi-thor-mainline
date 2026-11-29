/*
 * probe137: configfs 到底能不能建 gadget —— 把 /sys/kernel/config 的内容、
 *           以及 mkdir 的返回值全写进 trace（8-slot 通道）。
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
#define O_RDWR      2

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
	while (*s && rl < 4000)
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
		if (rl < 4000)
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

static void step(const char *tag, s64 v)
{
	if (rl > 3200) {	/* 快满了就把旧的挪走：直接重开 */
		rl = 0;
		ap("(trace rotated)\n");
	}
	ap(tag);
	ap(" ret=");
	apln(v);
	apnl();
	flush();
}

void _start(void)
{
	static char db[2048];
	s64 fd, n;
	int tries;

	rl = 0;
	ap("# p137 configfs probe\n");
	flush();

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc2(SYS_mkdir, (s64)"/sys", 0755);
	step("M dev", sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0));
	step("M proc", sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0));
	step("M sysfs", sc5(SYS_mount, (s64)"sysfs", (s64)"/sys", (s64)"sysfs", 0, 0));

	step("mkdir /sys/kernel/config", sc2(SYS_mkdir, (s64)"/sys/kernel/config", 0755));
	step("M configfs",
	     sc5(SYS_mount, (s64)"configfs", (s64)"/sys/kernel/config", (s64)"configfs", 0, 0));
	step("faccess cfg", sc4(SYS_faccessat, -100, (s64)"/sys/kernel/config", 0, 0));
	step("faccess usb_gadget",
	     sc4(SYS_faccessat, -100, (s64)"/sys/kernel/config/usb_gadget", 0, 0));

	/* 列 /sys/kernel/config */
	ap("--- ls /sys/kernel/config ---");
	apnl();
	fd = sc4(SYS_openat, -100, (s64)"/sys/kernel/config", O_RDONLY, 0);
	step("open cfg", fd);
	if (fd >= 0) {
		for (tries = 0; tries < 4; tries++) {
			long off = 0;

			n = sc3(SYS_getdents64, fd, (s64)db, 2048);
			if (n <= 0)
				break;
			while (off < n) {
				unsigned short reclen = *(unsigned short *)(db + off + 16);
				char *nm = db + off + 19;

				if (reclen == 0)
					break;
				if (nm[0] != '.') {
					ap(nm);
					apnl();
				}
				off += reclen;
			}
		}
		sc1(SYS_close, fd);
	}
	flush();

	step("mkdir usb_gadget/g1",
	     sc2(SYS_mkdir, (s64)"/sys/kernel/config/usb_gadget/g1", 0755));
	step("faccess g1/idVendor",
	     sc4(SYS_faccessat, -100, (s64)"/sys/kernel/config/usb_gadget/g1/idVendor", 0, 0));

	/* /sys/class/udc 内容 */
	ap("--- ls /sys/class/udc ---");
	apnl();
	fd = sc4(SYS_openat, -100, (s64)"/sys/class/udc", O_RDONLY, 0);
	if (fd >= 0) {
		n = sc3(SYS_getdents64, fd, (s64)db, 2048);
		if (n > 0) {
			long off = 0;

			while (off < n) {
				unsigned short reclen = *(unsigned short *)(db + off + 16);
				char *nm = db + off + 19;

				if (reclen == 0)
					break;
				if (nm[0] != '.') {
					ap(nm);
					apnl();
				}
				off += reclen;
			}
		}
		sc1(SYS_close, fd);
	}
	ap("--- ls /sys/class ---");
	apnl();
	fd = sc4(SYS_openat, -100, (s64)"/sys/class", O_RDONLY, 0);
	if (fd >= 0) {
		n = sc3(SYS_getdents64, fd, (s64)db, 2048);
		if (n > 0) {
			long off = 0;

			while (off < n) {
				unsigned short reclen = *(unsigned short *)(db + off + 16);
				char *nm = db + off + 19;

				if (reclen == 0)
					break;
				if (nm[0] != '.') {
					ap(nm);
					ap(' ');
				}
				off += reclen;
			}
			apnl();
		}
		sc1(SYS_close, fd);
	}

	step("DONE", 0);
	{
		s64 b = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", 1, 0);

		if (b >= 0)
			sc3(SYS_write, b, (s64)"b", 1);
	}
	for (;;)
		slp_ms(1000);
}