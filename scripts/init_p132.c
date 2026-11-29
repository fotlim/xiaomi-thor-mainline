/*
 * probe132: gadget 建立过程的"每一步都落盘"，用来定位 p131 到底卡在哪一步。
 *
 * 落盘格式：一块 4096 字节，每完成一步追加一行并立刻 fsync。
 * 结束前不做日志覆盖，这样磁盘上留下的一定是最后完成的步骤。
 *
 * 若最后一行是 S9(tty open)，说明 gadget 建成功、卡在后面读 kmsg 之前；
 * 若卡在 S6(写 UDC)，说明是绑 UDC 那一步把内核卡死了。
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
#define SYS_symlinkat  36
#define SYS_mount      40
#define SYS_openat     56
#define SYS_close      57
#define SYS_getdents64 61
#define SYS_lseek      62
#define SYS_read       63
#define SYS_write      64
#define SYS_fsync      82
#define SYS_nanosleep  101

#define O_RDONLY    0
#define O_WRONLY    1
#define O_RDWR      2
#define O_NONBLOCK  0x800
#define O_DIRECTORY 0x10000

#define OFF_A 49283072L
#define OFF_B 45613056L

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
	if (rl < 4000)
		rep[rl++] = '\n';
}

static void flush(void)
{
	s64 fd;

	fd = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDWR, 0);
	if (fd < 0) {
		ap("!! no /dev/sda\n");
		return;
	}
	/* 两个 slot 都写：Android 每次启动只擦掉其中一个 */
	if (sc3(SYS_lseek, fd, OFF_A, 0) >= 0) {
		sc3(SYS_write, fd, (s64)rep, 4096);
		sc1(SYS_fsync, fd);
	}
	if (sc3(SYS_lseek, fd, OFF_B, 0) >= 0) {
		sc3(SYS_write, fd, (s64)rep, 4096);
		sc1(SYS_fsync, fd);
	}
	sc1(SYS_close, fd);
}

/* 记一步：S<n> ret=<v> */
static void step(const char *tag, s64 v)
{
	ap(tag);
	ap(" ret=");
	apln(v);
	apnl();
	flush();
}

static void mk(const char *path, const char *tag)
{
	step(tag, sc2(SYS_mkdir, (s64)path, 0755));
}

static s64 wf(const char *path, const char *val)
{
	s64 fd, n, l = 0;

	while (val[l])
		l++;
	fd = sc4(SYS_openat, -100, (s64)path, O_WRONLY, 0);
	if (fd < 0)
		return fd;
	n = sc3(SYS_write, fd, (s64)val, l);
	sc1(SYS_close, fd);
	return n;
}

static s64 read_udc(char *out, int max)
{
	static char db[1024];
	s64 fd, n;

	fd = sc4(SYS_openat, -100, (s64)"/sys/class/udc", O_RDONLY | O_DIRECTORY, 0);
	if (fd < 0)
		return fd;
	n = sc3(SYS_getdents64, fd, (s64)db, 1024);
	sc1(SYS_close, fd);
	if (n <= 0)
		return -1;
	{
		long off = 0;

		while (off < n) {
			unsigned short reclen = *(unsigned short *)(db + off + 16);
			char *nm = db + off + 19;
			int i = 0;

			if (nm[0] != '.') {
				while (nm[i] && i < max - 1) {
					out[i] = nm[i];
					i++;
				}
				out[i] = 0;
				return 0;
			}
			off += reclen;
		}
	}
	return -1;
}

void _start(void)
{
	char udc[64];
	s64 v;
	int tries;

	(void)v;
	rl = 0;	/* rep 在 .bss 里，本来就是全 0 */

	ap("# p132 step trace\n");
	flush();

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	mk("/dev", "S0 mkdir dev");
	step("S1 mount devtmpfs",
	     sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0));
	mk("/proc", "S2a mkdir proc");
	step("S2 mount proc",
	     sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0));
	mk("/sys", "S3a mkdir sys");
	step("S3 mount sysfs",
	     sc5(SYS_mount, (s64)"sysfs", (s64)"/sys", (s64)"sysfs", 0, 0));
	mk("/sys/kernel/config", "S4a mkdir cfgdir");
	step("S4 mount configfs",
	     sc5(SYS_mount, (s64)"configfs", (s64)"/sys/kernel/config", (s64)"configfs", 0, 0));

	/* 等 UDC */
	udc[0] = 0;
	for (tries = 0; tries < 60; tries++) {
		if (read_udc(udc, sizeof(udc)) == 0 && udc[0])
			break;
		slp_ms(500);
	}
	step("S5 udc", udc[0] ? tries : -1);
	if (!udc[0]) {
		ap("NO-UDC\n");
		flush();
		goto out;
	}
	ap(udc);
	apnl();
	flush();

	mk("/sys/kernel/config/usb_gadget/g1", "S6 gadget dir");
	step("S7 idVendor", wf("/sys/kernel/config/usb_gadget/g1/idVendor", "1d6b"));
	step("S8 idProduct", wf("/sys/kernel/config/usb_gadget/g1/idProduct", "0104"));
	mk("/sys/kernel/config/usb_gadget/g1/strings", "S9 strings");
	mk("/sys/kernel/config/usb_gadget/g1/strings/0x409", "S10 strings/0x409");
	step("S11 serialnumber",
	     wf("/sys/kernel/config/usb_gadget/g1/strings/0x409/serialnumber", "thor0001"));
	mk("/sys/kernel/config/usb_gadget/g1/configs", "S12 configs");
	mk("/sys/kernel/config/usb_gadget/g1/configs/c.1", "S13 configs/c.1");
	mk("/sys/kernel/config/usb_gadget/g1/functions", "S14 functions");
	mk("/sys/kernel/config/usb_gadget/g1/functions/acm.GS0", "S15 acm.GS0");
	step("S16 symlink",
	     sc3(SYS_symlinkat, (s64)"/sys/kernel/config/usb_gadget/g1/functions/acm.GS0",
		 -100, (s64)"/sys/kernel/config/usb_gadget/g1/configs/c.1/acm.GS0"));
	step("S17 write UDC", wf("/sys/kernel/config/usb_gadget/g1/UDC", udc));

	slp_ms(2000);

	/* ttyGS0 */
	{
		s64 fd = sc4(SYS_openat, -100, (s64)"/dev/ttyGS0", O_RDWR | O_NONBLOCK, 0);

		step("S18 open ttyGS0", fd);
		if (fd >= 0) {
			sc3(SYS_write, fd, (s64)"HELLO FROM THOR\r\n", 18);
			sc1(SYS_close, fd);
			step("S19 wrote hello", 0);
		}
	}

	/* 读 udc 状态 */
	{
		char q[128];
		int i = 0, j = 0;

		while ("/sys/class/udc/"[j]) {
			q[j] = "/sys/class/udc/"[j];
			j++;
		}
		while (udc[i] && j < 120) {
			q[j++] = udc[i++];
		}
		q[j++] = '/';
		q[j++] = 's';
		q[j++] = 't';
		q[j++] = 'a';
		q[j++] = 't';
		q[j++] = 'e';
		q[j] = 0;
		{
			s64 fd = sc4(SYS_openat, -100, (s64)q, O_RDONLY, 0);

			if (fd >= 0) {
				char b[64];
				s64 n = sc3(SYS_read, fd, (s64)b, 63);

				sc1(SYS_close, fd);
				if (n > 0) {
					b[n] = 0;
					ap("state=");
					ap(b);
					apnl();
					flush();
				}
			}
		}
	}

out:
	step("DONE", 0);
	{
		s64 b = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);

		if (b >= 0)
			sc3(SYS_write, b, (s64)"b", 1);
	}
	for (;;)
		slp_ms(1000);
}