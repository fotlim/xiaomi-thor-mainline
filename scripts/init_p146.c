/*
 * probe146: 只列 debugfs 目录 + 试几个候选路径（找 dwc3 的 regdump） p143 + 读 dwc3 的 debugfs regdump（看 DSTS.SESSVLD / CONNDONE / DCTL.RUN_STOP）
 *           顺便把 /sys/class/udc/a600000.usb/state、soft_connect 结果一起写进 trace。
 *
 * trace 在 slot +128 KiB；regdump 文本在 slot +132 KiB（8192 字节）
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
#define SYS_symlinkat  36
#define SYS_mount      40
#define SYS_faccessat  48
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
#define R_OFF      135168L	/* +132 KiB: regdump */

static char rep[4096];
static long rl;
static char rd[8192];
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

static void step(const char *tag, s64 v)
{
	ap(tag);
	ap(" ret=");
	apln(v);
	apnl();
	flush();
}

static s64 mkdirat(const char *p)
{
	return sc3(SYS_mkdirat, AT_FDCWD, (s64)p, 0755);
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

static s64 first_entry(const char *path, char *out, int max)
{
	static char db[2048];
	s64 fd, n;

	fd = sc4(SYS_openat, -100, (s64)path, O_RDONLY, 0);
	if (fd < 0)
		return fd;
	n = sc3(SYS_getdents64, fd, (s64)db, 2048);
	sc1(SYS_close, fd);
	if (n <= 0)
		return -1;
	{
		long off = 0;
		int guard = 0;

		while (off < n && guard++ < 128) {
			unsigned short reclen = *(unsigned short *)(db + off + 16);
			char *nm = db + off + 19;
			int i = 0;

			if (reclen == 0)
				break;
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
	char q[180];
	s64 fd, n;
	int tries, i;

	rl = 0;
	mkdirat("/dev");
	mkdirat("/proc");
	mkdirat("/sys");
	step("M dev", sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0));
	ap("# p145 dwc3 regdump\n");
	flush();
	step("M proc", sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0));
	step("M sysfs", sc5(SYS_mount, (s64)"sysfs", (s64)"/sys", (s64)"sysfs", 0, 0));
	mkdirat("/sys/kernel/config");
	step("M configfs",
	     sc5(SYS_mount, (s64)"configfs", (s64)"/sys/kernel/config", (s64)"configfs", 0, 0));

	udc[0] = 0;
	for (tries = 0; tries < 60; tries++) {
		if (first_entry("/sys/class/udc", udc, sizeof(udc)) == 0 && udc[0])
			break;
		slp_ms(500);
	}
	step("udc", udc[0] ? 0 : -1);
	if (!udc[0])
		goto out;
	ap("udc=");
	ap(udc);
	apnl();
	flush();

	mkdirat("/sys/kernel/config/usb_gadget/g1");
	wf("/sys/kernel/config/usb_gadget/g1/idVendor", "0x1d6b");
	step("idProduct", wf("/sys/kernel/config/usb_gadget/g1/idProduct", "0x0104"));
	mkdirat("/sys/kernel/config/usb_gadget/g1/strings");
	mkdirat("/sys/kernel/config/usb_gadget/g1/strings/0x409");
	wf("/sys/kernel/config/usb_gadget/g1/strings/0x409/serialnumber", "thor0001");
	mkdirat("/sys/kernel/config/usb_gadget/g1/configs");
	mkdirat("/sys/kernel/config/usb_gadget/g1/configs/c.1");
	mkdirat("/sys/kernel/config/usb_gadget/g1/functions");
	mkdirat("/sys/kernel/config/usb_gadget/g1/functions/acm.GS0");
	step("symlink", sc3(SYS_symlinkat,
	     (s64)"/sys/kernel/config/usb_gadget/g1/functions/acm.GS0",
	     AT_FDCWD, (s64)"/sys/kernel/config/usb_gadget/g1/configs/c.1/acm.GS0"));
	step("bind UDC", wf("/sys/kernel/config/usb_gadget/g1/UDC", udc));

	/* udc 下某个属性文件的路径构造 */
#define MKUDC(suffix) do { \
	int j = 0, k = 0; \
	while ("/sys/class/udc/"[j]) { q[j] = "/sys/class/udc/"[j]; j++; } \
	while (udc[k] && j < 150) q[j++] = udc[k++]; \
	{ const char *suf = suffix; int m = 0; while (suf[m]) q[j++] = suf[m++]; } \
	q[j] = 0; \
} while (0)

	MKUDC("/soft_connect");
	step("soft_connect", wf(q, "connect"));
	slp_ms(2000);

	MKUDC("/state");
	fd = sc4(SYS_openat, -100, (s64)q, O_RDONLY, 0);
	if (fd >= 0) {
		char b[64];

		n = sc3(SYS_read, fd, (s64)b, 63);
		sc1(SYS_close, fd);
		if (n > 0) {
			b[n] = 0;
			ap("state=");
			ap(b);
			apnl();
			flush();
		}
	} else {
		step("state open", fd);
	}

	/* dwc3 debugfs regdump */
	mkdirat("/sys/kernel/debug");
	step("M debugfs",
	     sc5(SYS_mount, (s64)"debugfs", (s64)"/sys/kernel/debug", (s64)"debugfs", 0, 0));
	/* 先列 /sys/kernel/debug 顶层，再试几个候选 */
	{
		static char db[2048];
		s64 dfd = sc4(SYS_openat, -100, (s64)"/sys/kernel/debug", O_RDONLY, 0);

		step("open debug", dfd);
		if (dfd >= 0) {
			s64 dn = sc3(SYS_getdents64, dfd, (s64)db, 2048);

			sc1(SYS_close, dfd);
			if (dn > 0) {
				long off = 0;

				ap("ls:");
				while (off < dn) {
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
				apnl();
				flush();
			}
		}
	}
	step("regdump a600000", sc4(SYS_faccessat, -100,
	     (s64)"/sys/kernel/debug/a600000.usb/regdump", 0, 0));
	step("regdump dwc3.0.auto", sc4(SYS_faccessat, -100,
	     (s64)"/sys/kernel/debug/dwc3.0.auto/regdump", 0, 0));
	step("regdump 1c00000", sc4(SYS_faccessat, -100,
	     (s64)"/sys/kernel/debug/1c00000.usb/regdump", 0, 0));
	step("dir a600000", sc4(SYS_faccessat, -100,
	     (s64)"/sys/kernel/debug/a600000.usb", 0, 0));
	step("open regdump", fd = sc4(SYS_openat, -100,
	     (s64)"/sys/kernel/debug/a600000.usb/regdump", O_RDONLY, 0));
	if (fd >= 0) {
		long total = 0;

		for (;;) {
			long room = 8192 - total;

			if (room <= 0)
				break;
			n = sc3(SYS_read, fd, (s64)(rd + total), room);
			if (n <= 0)
				break;
			total += n;
		}
		sc1(SYS_close, fd);
		step("regdump bytes", total);
		{
			long len = (total + 4095) & ~4095L;
			s64 w = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDWR, 0);

			if (len < 4096)
				len = 4096;
			if (len > 8192)
				len = 8192;
			for (i = total; i < len; i++)
				rd[i] = 0;
			if (w >= 0) {
				for (i = 0; i < NSLOT; i++) {
					s64 off = MTD_BASE + (s64)i * SLOT_SIZE + R_OFF;

					if (sc3(SYS_lseek, w, off, 0) < 0)
						continue;
					sc3(SYS_write, w, (s64)rd, len);
				}
				sc1(SYS_fsync, w);
				sc1(SYS_close, w);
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